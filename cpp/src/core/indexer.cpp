#include "core/indexer.hpp"
#include "core/graph.hpp"
#include "core/manifest.hpp"
#include "core/snapshot.hpp"

namespace qdcg::core {

namespace {

// STUB replace with treesitter and SCIP
// remove gnu::unused attribute
Graph build_graph_from_repo(const std::filesystem::path &repo [[gnu::unused]]) {
  Graph g;

  auto f = g.add_file(
      {.path = "demo.py", .sha256 = "abc", .language = Lang::Python});

  auto a = g.add_node({.kind = NodeKind::Function,
                       .name = "foo",
                       .qualified_name = "demo.foo",
                       .file_id = f});

  auto b = g.add_node({.kind = NodeKind::Function,
                       .name = "bar",
                       .qualified_name = "demo.bar",
                       .file_id = f});

  g.add_edge({.src = a, .dst = b, .kind = EdgeKind::Calls});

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
