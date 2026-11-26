#pragma once

#include "core/graph.hpp"

#include <filesystem>

namespace qdcg::core {

Graph snapshot_load(const std::filesystem::path &path);

void snapshot_save(const Graph &graph, const std::filesystem::path &path);

} // namespace qdcg::core
