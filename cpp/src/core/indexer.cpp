#include "core/indexer.hpp"
#include "core/graph.hpp"
#include "core/manifest.hpp"
#include "core/snapshot.hpp"

#include "core/lang/ts/tsextractor.hpp"

#include <openssl/evp.h>
#include <openssl/sha.h>

#include <fstream>
#include <print>

namespace qdcg::core {

namespace {

std::string sha256_file(const std::filesystem::path &path) {
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return "";

  std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),
                                                              EVP_MD_CTX_free);
  if (!ctx)
    return "";

  if (EVP_DigestInit_ex(ctx.get(), EVP_sha256(), nullptr) != 1)
    return "";

  char buf[8192];
  while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
    if (EVP_DigestUpdate(ctx.get(), buf,
                         static_cast<std::size_t>(in.gcount())) != 1)
      return "";
  }

  unsigned char hash[EVP_MAX_MD_SIZE];
  unsigned int hash_len = 0;
  if (EVP_DigestFinal_ex(ctx.get(), hash, &hash_len) != 1)
    return "";

  static constexpr char hex[] = "0123456789abcdef";
  std::string out;
  out.reserve(hash_len * 2);

  for (unsigned int i = 0; i < hash_len; ++i) {
    out.push_back(hex[hash[i] >> 4]);
    out.push_back(hex[hash[i] & 0xF]);
  }

  return out;
}

std::uint64_t count_lines(const std::filesystem::path &path) {
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return 0;

  std::uint64_t count = 0;
  std::string line;

  while (std::getline(in, line))
    ++count;

  return count;
}

bool should_skip(const std::string &rel) {
  static constexpr std::string_view dirs[] = {
      ".qdcg/", "__pycache__/",  ".git/", ".venv/", "venv/",
      "env/",   "node_modules/", ".tox/", "build/", "dist/",
  };

  for (auto d : dirs) {
    if (rel.starts_with(d))
      return true;

    if (rel.find("/" + std::string(d)) != std::string::npos)
      return true;
  }

  return false;
}

// TODO add SCIP
Graph build_graph_from_repo(const std::filesystem::path &repo) {
  namespace fs = std::filesystem;

  std::vector<fs::path> files;

  for (const auto &entry : fs::recursive_directory_iterator(
           repo, fs::directory_options::skip_permission_denied)) {
    if (!entry.is_regular_file())
      continue;

    if (entry.path().extension() != ".py")
      continue;

    auto rel = fs::relative(entry.path(), repo).generic_string();
    if (should_skip(rel))
      continue;

    files.push_back(entry.path());
  }

  std::sort(files.begin(), files.end());

  Graph g;

  std::vector<FileId> file_ids;
  file_ids.reserve(files.size());

  for (const auto &abs_path : files) {
    const auto rel = fs::relative(abs_path, repo).generic_string();
    const auto module =
        qdcg::core::lang::ts::module_name_from_path(repo, abs_path);

    const FileId fid = g.add_file({
        .path = rel,
        .sha256 = sha256_file(abs_path),
        .language = Lang::Python,
    });

    const NodeId nid = g.add_node({
        .kind = NodeKind::File,
        .name = abs_path.filename().string(),
        .qualified_name = module,
        .file_id = fid,
        .start_line = 1,
        .end_line = count_lines(abs_path),
    });

    if (fid != nid) {
      throw std::runtime_error("build_graph_from_repo: file/node id drift at " +
                               rel);
    }

    file_ids.push_back(fid);
  }

  for (std::size_t i = 0; i < files.size(); ++i) {
    auto extractor = qdcg::core::lang::ts::make_extractor_for(repo, files[i]);
    if (!extractor)
      continue;

    std::string err;
    auto nodes = extractor->extract(files[i], err);
    if (!err.empty()) {
      std::println(stderr, "WARN: {}: {}", files[i].string(), err);
      continue;
    }

    for (auto &n : nodes) {
      n.file_id = file_ids[i];
      const NodeId nid = g.add_node(std::move(n));
      g.add_edge({.src = file_ids[i], .dst = nid, .kind = EdgeKind::Contains});
    }
  }

  return g;
}

// STUB replace with real merkle
std::string compute_merkle_root(const Graph &g) {
  std::string combined;

  for (const auto &f : g.files)
    combined += f.sha256;

  std::size_t h = std::hash<std::string>{}(combined);
  char buf[17];

  std::snprintf(buf, sizeof(buf), "%016zx", h);

  return std::string(buf) + std::string(buf);
}

std::string now_iso8601() {
  std::time_t now = std::time(nullptr);
  std::tm utc_tm{};

  gmtime_r(&now, &utc_tm);

  std::ostringstream oss;
  oss << std::put_time(&utc_tm, "%Y-%m-%dT%H:%M:%SZ");

  return oss.str();
}

} // namespace

IndexResult build_full(const IndexOptions &opts) {
  std::error_code ec;
  std::filesystem::create_directories(opts.qdcg_dir, ec);
  if (ec)
    return {.ok = false,
            .error = "cannot create " + opts.qdcg_dir.string() + ": " +
                     ec.message()};

  Graph g = build_graph_from_repo(opts.repo);
  g.build_indexes();

  std::string merkle = compute_merkle_root(g);
  auto filename = snapshot_filename_from_merkle(merkle);
  auto snap_path = snapshot_path(opts.qdcg_dir, filename.string());

  auto manifest_path = opts.qdcg_dir / "manifest.json";
  Manifest manifest{manifest_path};

  if (!manifest.snapshots.empty() &&
      manifest.snapshots.front() == filename.string()) {
    manifest.git_head = opts.git_head;
    manifest.save(manifest_path);
    return {
        .ok = true, .changed = false, .snapshot_filename = filename.string()};
  }

  snapshot_save(g, snap_path);

  manifest.format_version = kFormatVersion;
  manifest.git_head = opts.git_head;
  manifest.merkle_root = merkle;
  manifest.built_at = now_iso8601();
  manifest.snapshots.insert(manifest.snapshots.begin(), filename.string());

  // maintain 3 snapshots, delete older ones
  while (manifest.snapshots.size() > 3) {
    auto stale = manifest.snapshots.back();
    manifest.snapshots.pop_back();
    std::error_code ec;
    std::filesystem::remove(snapshot_path(opts.qdcg_dir, stale), ec);
  }

  manifest.save(manifest_path);

  return {.ok = true, .changed = true, .snapshot_filename = filename.string()};
}

} // namespace qdcg::core
