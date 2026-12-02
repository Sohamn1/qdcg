#pragma once

#include "core/graph.hpp"

#include <cstdint>
#include <nlohmann/json.hpp>

#include <string_view>

namespace qdcg::core {

struct Query {
  std::string op;
  std::string symbol;
  int64_t context = 0;
};

struct QueryEngine {

private:
  const Graph &graph;

  nlohmann::json find_def(std::string_view symbol, int64_t context) const;

  nlohmann::json find_refs(std::string_view symbol, int64_t context) const;

  nlohmann::json call_graph(std::string_view symbol, int64_t context) const;

  nlohmann::json file_context(std::string_view path) const;

public:
  explicit QueryEngine(const Graph &graph) : graph(graph) {}

  nlohmann::json exec_query(const Query &q) const;
};

} // namespace qdcg::core
