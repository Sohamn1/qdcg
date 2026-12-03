#pragma once

#include <filesystem>

namespace qdcg::core {

struct IndexOptions {
  std::filesystem::path repo;
  std::filesystem::path qdcg_dir;
  std::string git_head;
};

enum class BuildStatus : std::uint8_t {
  Failed,
  Unchanged,
  Built,
  Reindexed,
};

struct IndexResult {
  BuildStatus status = BuildStatus::Failed;
  std::string snapshot_filename = "";
  std::string error = "";
};

IndexResult build_full(const IndexOptions &opts);

IndexResult build_incremental(const IndexOptions &opts);

} // namespace qdcg::core
