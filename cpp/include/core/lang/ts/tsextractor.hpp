#pragma once

#include "core/graph.hpp"

#include <filesystem>

namespace qdcg::core::lang::ts {

struct TSExtractor {

private:
  std::filesystem::path repo_root_;

public:
  explicit TSExtractor(std::filesystem::path repo_root)
      : repo_root_(std::move(repo_root)) {}

  virtual ~TSExtractor() = default;

  virtual Lang language() const = 0;

  virtual std::string
  module_name(const std::filesystem::path &abs_path) const = 0;

  virtual std::vector<Node> extract(const std::filesystem::path &abs_path,
                                    std::string &error) = 0;

protected:
  const std::filesystem::path &repo_root() const { return repo_root_; }
};

std::unique_ptr<TSExtractor>
make_extractor(Lang lang, const std::filesystem::path &repo_root);

std::unique_ptr<TSExtractor>
make_extractor_for(const std::filesystem::path &repo_root,
                   const std::filesystem::path &path);

std::string module_name_from_path(const std::filesystem::path &repo_root,
                                  const std::filesystem::path &abs_path);

} // namespace qdcg::core::lang::ts
