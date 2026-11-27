#pragma once

#include "core/graph.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace qdcg::core {

struct Manifest {
  std::uint32_t format_version = kFormatVersion;

  std::string git_head;
  std::string merkle_root;
  std::string built_at;
  std::vector<std::string> snapshots;

  Manifest() = default;

  // load
  explicit Manifest(const std::filesystem::path &path);

  void save(const std::filesystem::path &path) const;
};

std::filesystem::path
snapshot_filename_from_merkle(std::string_view merkle_root);

std::filesystem::path snapshot_path(const std::filesystem::path &qdcg_dir,
                                    std::string_view filename);

} // namespace qdcg::core
