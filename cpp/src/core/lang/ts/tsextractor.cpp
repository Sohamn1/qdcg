#include "core/lang/ts/tsextractor.hpp"
#include "core/graph.hpp"

#include "core/lang/ts/pythontsextractor.hpp"

#include <memory>

namespace qdcg::core::lang::ts {

std::unique_ptr<TSExtractor>
make_extractor(Lang lang, const std::filesystem::path &repo_root) {
  switch (lang) {
  case Lang::Unspecified:
    return nullptr;

  case Lang::Python:
    return std::make_unique<PythonTSExtractor>(repo_root);

    // TODO other language TSExtractors
  case Lang::JavaScript:
  case Lang::C:

  default:
    return nullptr;
  }
}

std::unique_ptr<TSExtractor>
make_extractor_for(const std::filesystem::path &repo_root,
                   const std::filesystem::path &path) {
  auto ext = path.extension().string();

  if (ext == ".py")
    return make_extractor(Lang::Python, repo_root);

  if (ext == ".js")
    return make_extractor(Lang::JavaScript, repo_root);

  if (ext == ".c" || ext == ".h")
    return make_extractor(Lang::C, repo_root);

  return nullptr;
}

} // namespace qdcg::core::lang::ts
