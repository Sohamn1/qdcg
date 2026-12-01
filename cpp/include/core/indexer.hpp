#pragma once

#include <filesystem>

namespace qdcg::core {

struct IndexOptions {
  std::filesystem::path repo;
  std::filesystem::path qdcg_dir;
  std::string git_head;
};

struct IndexResult {
  bool ok = false;
  bool changed = false;
  std::string snapshot_filename = "";
  std::string error = "";
};

IndexResult build_full(const IndexOptions &opts);

IndexResult build_incremental(const IndexOptions &opts);

} // namespace qdcg::core
