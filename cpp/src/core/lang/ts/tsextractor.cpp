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

std::string module_name_from_path(const std::filesystem::path &repo_root,
                                  const std::filesystem::path &abs_path) {
  auto rel = std::filesystem::relative(abs_path, repo_root);
  std::string s = rel.generic_string();

  if (s.ends_with(".py"))
    s.resize(s.size() - 3);

  if (s.ends_with(".js"))
    s.resize(s.size() - 3);

  if (s.ends_with(".c") || s.ends_with(".h"))
    s.resize(s.size() - 2);

  // TODO Other langs

  std::replace(s.begin(), s.end(), '/', '.');

  return s;
}

} // namespace qdcg::core::lang::ts
