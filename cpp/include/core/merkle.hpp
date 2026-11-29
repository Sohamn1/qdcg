#pragma once

#include "core/graph.hpp"

#include <cstdint>
#include <filesystem>

namespace qdcg::core {

struct FileChange {
  enum class Kind : std::uint8_t { Added, Modified, Removed };

  std::filesystem::path path;
  Kind kind;
};

std::string merkle_root(std::span<const FileRecord> files);

std::vector<FileChange> diff_files(std::span<const FileRecord> old_files,
                                   std::span<const FileRecord> new_files);

} // namespace qdcg::core
