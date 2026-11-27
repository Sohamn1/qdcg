#include "core/manifest.hpp"
#include "core/errors.hpp"

#include <simdjson.h>

#include <fstream>

namespace qdcg::core {

namespace {

constexpr std::size_t kPrefixLen = 8;

std::string json_escape(std::string_view s) {
  std::string out;
  out.reserve(s.size() + 4);
  for (char c : s) {
    switch (c) {
    case '"':
      out += "\\\"";
      break;
    case '\\':
      out += "\\\\";
      break;
    case '\n':
      out += "\\n";
      break;
    case '\r':
      out += "\\r";
      break;
    case '\t':
      out += "\\t";
      break;
    default:
      out += c;
      break;
    }
  }
  return out;
}

std::string require_string(simdjson::dom::object &obj, std::string_view key) {
  std::string_view val;
  if (obj[key].get_string().get(val) != simdjson::SUCCESS) {
    throw errors::manifest_corrupt("missing or non-string field '" +
                                   std::string(key) + "'");
  }
  return std::string(val);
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

  simdjson::dom::parser parser;
  simdjson::dom::element doc;

  auto err = parser.parse(bytes).get(doc);

  if (err != simdjson::SUCCESS)
    throw errors::manifest_corrupt("JSON parse failed for " + path.string() +
                                   ": " + simdjson::error_message(err));

  if (doc.type() != simdjson::dom::element_type::OBJECT)
    throw errors::manifest_corrupt("top-level is not an object in " +
                                   path.string());

  auto obj = doc.get_object().value();

  std::uint64_t fv = 0;

  if (obj["format_version"].get_uint64().get(fv) != simdjson::SUCCESS) {
    throw errors::manifest_corrupt("missing format_version in " +
                                   path.string());
  }

  if (fv != kFormatVersion)
    throw errors::manifest_mismatch(static_cast<std::uint32_t>(fv),
                                    kFormatVersion);

  format_version = static_cast<std::uint32_t>(fv);

  git_head = require_string(obj, "git_head");
  merkle_root = require_string(obj, "merkle_root");
  built_at = require_string(obj, "built_at");

  snapshots.clear();

  simdjson::dom::array arr;

  if (obj["snapshots"].get_array().get(arr) != simdjson::SUCCESS) {
    throw errors::manifest_corrupt(
        "'snapshots' is missing or not an array in " + path.string());
  }

  for (auto elem : arr) {
    std::string_view s;

    if (elem.get_string().get(s) != simdjson::SUCCESS) {
      throw errors::manifest_corrupt("'snapshots' contains a non-string in " +
                                     path.string());
    }

    snapshots.emplace_back(s);
  }
}

void Manifest::save(const std::filesystem::path &path) const {
  std::ostringstream out;

  out << "{\n";
  out << "  \"format_version\": " << format_version << ",\n";
  out << "  \"git_head\": \"" << json_escape(git_head) << "\",\n";
  out << "  \"merkle_root\": \"" << json_escape(merkle_root) << "\",\n";
  out << "  \"built_at\": \"" << json_escape(built_at) << "\",\n";
  out << "  \"snapshots\": [";

  for (std::size_t i = 0; i < snapshots.size(); ++i) {
    if (i > 0)
      out << ", ";
    out << "\"" << json_escape(snapshots[i]) << "\"";
  }

  out << "]\n";
  out << "}\n";

  auto tmp = path;
  tmp += ".tmp";

  if (path.has_parent_path()) {
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
  }

  {
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f)
      throw std::runtime_error("manifest: cannot open " + tmp.string() +
                               " for writing");

    f << out.str();
    if (!f) {
      std::filesystem::remove(tmp);
      throw std::runtime_error("manifest: write failed for " + tmp.string());
    }
  }

  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);

  if (ec) {
    std::filesystem::remove(tmp, ec);
    throw std::runtime_error("manifest: rename failed " + tmp.string() +
                             " -> " + path.string() + ": " + ec.message());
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
