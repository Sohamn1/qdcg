#include "core/graph.hpp"
#include "core/lang/ts/pythontsextractor.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>

using namespace qdcg::core;

TEST_CASE("PythonTSExtractor: hello world") {
  auto repo = std::filesystem::temp_directory_path() / "qdcg-ts-main";
  std::filesystem::remove_all(repo);
  std::filesystem::create_directories(repo);

  auto file = repo / "test.py";

  {
    std::ofstream f(file);
    f << "def main():\n"
         "    print(\"Hello, World\")\n"
         "\n"
         "\n"
         "if __name__ == \"__main__\":\n"
         "    main()\n";
  }

  lang::ts::PythonTSExtractor ex(repo);
  std::string err;
  auto nodes = ex.extract(file, err);

  std::filesystem::remove_all(repo);

  REQUIRE(err.empty());
  REQUIRE(nodes.size() == 1);
  CHECK(nodes[0].name == "main");
  CHECK(nodes[0].kind == NodeKind::Function);
  CHECK(nodes[0].qualified_name == "test.main");
  CHECK(nodes[0].start_line == 1);
  CHECK(nodes[0].end_line == 2);
}

TEST_CASE("PythonTSExtractor: class with method vs function") {
  auto repo = std::filesystem::temp_directory_path() / "qdcg-ts-main";
  std::filesystem::remove_all(repo);
  std::filesystem::create_directories(repo);

  auto file = repo / "test.py";

  {
    std::ofstream f(file);
    f << "class Greeter:\n"
         "    def greet(self, name):\n"
         "        return f\"Hello, {name}\"\n"
         "def greet(name):\n"
         "    return f\"Hello, {name}, from another function!\"\n";
  }

  lang::ts::PythonTSExtractor ex(repo);
  std::string err;

  auto nodes = ex.extract(file, err);

  std::filesystem::remove_all(repo);

  REQUIRE(nodes.size() == 3);

  CHECK(nodes[0].kind == NodeKind::Class);
  CHECK(nodes[0].qualified_name == "test.Greeter");

  CHECK(nodes[1].kind == NodeKind::Method);
  CHECK(nodes[1].qualified_name == "test.Greeter.greet");
  CHECK(nodes[1].start_line == 2);
  CHECK(nodes[1].end_line == 3);

  CHECK(nodes[2].kind == NodeKind::Function);
  CHECK(nodes[2].qualified_name == "test.greet");
  CHECK(nodes[2].start_line == 4);
  CHECK(nodes[2].end_line == 5);
}

TEST_CASE("PythonTSExtractor: function-local variables vs global variables") {
  auto repo = std::filesystem::temp_directory_path() / "qdcg-ts-main";
  std::filesystem::remove_all(repo);
  std::filesystem::create_directories(repo);

  auto file = repo / "test.py";

  {
    std::ofstream f(file);
    f << "x = 67\n"
         "def f():\n"
         "    x = 1\n"
         "    return x\n";
  }

  lang::ts::PythonTSExtractor ex(repo);
  std::string err;

  auto nodes = ex.extract(file, err);

  std::filesystem::remove_all(repo);

  CHECK(nodes.size() == 2);
  CHECK(nodes[0].kind == NodeKind::Variable);
  CHECK(nodes[1].kind == NodeKind::Function);
}
