#pragma once

#include "core/lang/ts/tsextractor.hpp"

namespace qdcg::core::lang::ts {

struct PythonTSExtractor : public TSExtractor {

public:
  using TSExtractor::TSExtractor;

  Lang language() const override { return Lang::Python; };

  std::vector<Node> extract(const std::filesystem::path &abs_path,
                            std::string &error) override;
};

} // namespace qdcg::core::lang::ts
