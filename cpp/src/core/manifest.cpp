#include "core/manifest.hpp"
#include "core/errors.hpp"

#include <nlohmann/json.hpp>

#include <cctype>
#include <fstream>
#include <iterator>

namespace qdcg::core {

namespace {

constexpr std::size_t kPrefixLen = 8;

std::string require_string(const nlohmann::json &obj, std::string_view key,
                           const std::filesystem::path &path) {
  auto it = obj.find(key);

  if (it == obj.end() || !it->is_string()) {
    throw errors::manifest_corrupt("missing or non-string field '" +
                                   std::string(key) + "' in " + path.string());
  }

  return it->get<std::string>();
}

} // namespace

// load
Manifest::Manifest(const std::filesystem::path &path) {
  if (!std::filesystem::exists(path)) {
    format_version = kFormatVersion;
    return;
  }

  std::ifstream in(path, std::ios::binary);

  if (!in)
    throw errors::manifest_corrupt("cannot open " + path.string());

  std::string bytes((std::istreambuf_iterator<char>(in)),
                    std::istreambuf_iterator<char>());

  if (bytes.empty())
    throw errors::manifest_corrupt("empty file " + path.string());

  nlohmann::json doc;

  try {
    doc = nlohmann::json::parse(bytes);
  } catch (const nlohmann::json::parse_error &e) {
    throw errors::manifest_corrupt("JSON parse failed for " + path.string() +
                                   ": " + e.what());
  }

  if (!doc.is_object())
    throw errors::manifest_corrupt("top-level is not an object in " +
                                   path.string());

  auto it = doc.find("format_version");

  if (it == doc.end() || !it->is_number_unsigned()) {
    throw errors::manifest_corrupt("missing or invalid format_version in " +
                                   path.string());
  }

  const auto fv = it->get<std::uint64_t>();

  if (fv != kFormatVersion)
    throw errors::manifest_mismatch(static_cast<std::uint32_t>(fv),
                                    kFormatVersion);

  format_version = static_cast<std::uint32_t>(fv);

  git_head = require_string(doc, "git_head", path);
  merkle_root = require_string(doc, "merkle_root", path);
  built_at = require_string(doc, "built_at", path);

  auto snapshots_it = doc.find("snapshots");

  if (snapshots_it == doc.end() || !snapshots_it->is_array()) {
    throw errors::manifest_corrupt(
        "'snapshots' is missing or not an array in " + path.string());
  }

  snapshots.clear();
  snapshots.reserve(snapshots_it->size());

  for (const auto &elem : *snapshots_it) {
    if (!elem.is_string()) {
      throw errors::manifest_corrupt("'snapshots' contains a non-string in " +
                                     path.string());
    }

    snapshots.emplace_back(elem.get<std::string>());
  }
}

void Manifest::save(const std::filesystem::path &path) const {
  const nlohmann::json doc = {
      {"format_version", format_version}, {"git_head", git_head},
      {"merkle_root", merkle_root},       {"built_at", built_at},
      {"snapshots", snapshots},
  };

  auto tmp = path;
  tmp += ".tmp";

  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);

    if (ec)
      throw std::runtime_error("manifest: cannot create directory " +
                               path.parent_path().string() + ": " +
                               ec.message());
  }

  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);

    if (!f)
      throw std::runtime_error("manifest: cannot open " + tmp.string() +
                               " for writing");

    f << doc.dump(2) << '\n';

    if (!f) {
      f.close();
      std::error_code ec;
      std::filesystem::remove(tmp, ec);

      throw std::runtime_error("manifest: write failed for " + tmp.string());
    }
  }

  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);

  if (ec) {
    const auto error = ec.message();
    std::filesystem::remove(tmp);

    throw std::runtime_error("manifest: rename failed " + tmp.string() +
                             " -> " + path.string() + ": " + error);
  }
}

std::filesystem::path
snapshot_filename_from_merkle(std::string_view merkle_root) {
  if (auto colon = merkle_root.find(':'); colon != std::string_view::npos) {
    merkle_root.remove_prefix(colon + 1);
  } else if (auto dash = merkle_root.find('-');
             dash != std::string_view::npos && dash < 8) {
    merkle_root.remove_prefix(dash + 1);
  }

  if (merkle_root.size() < kPrefixLen) {
    throw std::invalid_argument(
        "snapshot_filename_from_merkle: merkle root too short (" +
        std::to_string(merkle_root.size()) + " chars): '" +
        std::string(merkle_root) + "'");
  }

  std::string prefix;
  prefix.reserve(kPrefixLen);

  for (std::size_t i = 0; i < kPrefixLen; ++i) {
    char c = static_cast<char>(
        std::tolower(static_cast<unsigned char>(merkle_root[i])));

    if (!std::isxdigit(static_cast<unsigned char>(c))) {
      throw std::invalid_argument(
          "snapshot_filename_from_merkle: non-hex character '" +
          std::string(1, merkle_root[i]) + "' at position " +
          std::to_string(i));
    }

    prefix.push_back(c);
  }

  return std::filesystem::path("snapshot_" + prefix + ".qdcg");
}

std::filesystem::path snapshot_path(const std::filesystem::path &qdcg_dir,
                                    std::string_view filename) {
  if (filename.empty())
    throw std::invalid_argument("snapshot_path: empty filename");

  if (filename.find('/') != std::string_view::npos ||
      filename.find('\\') != std::string_view::npos)
    throw std::invalid_argument(
        "snapshot_path: filename contains path separator: '" +
        std::string(filename) + "'");

  if (filename == "." || filename == "..")
    throw std::invalid_argument("snapshot_path: reserved filename: '" +
                                std::string(filename) + "'");

  return qdcg_dir / std::filesystem::path(std::string(filename));
}

} // namespace qdcg::core
