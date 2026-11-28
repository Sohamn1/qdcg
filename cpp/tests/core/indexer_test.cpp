#include "core/indexer.hpp"
#include "core/manifest.hpp"

#include <doctest/doctest.h>

#include <filesystem>

using namespace qdcg::core;

TEST_CASE("indexer: build_full creates snapshot and manifest") {
  auto repo = std::filesystem::temp_directory_path() / "qdcg-idx-test";
  std::filesystem::create_directories(repo);

  auto qdcg_dir = repo / ".qdcg";
  std::filesystem::create_directories(qdcg_dir);

  IndexOptions opts{repo, qdcg_dir, "deadbeef"};
  auto r = build_full(opts);

  CHECK(r.ok);
  CHECK(r.changed);
  CHECK(std::filesystem::exists(qdcg_dir / "manifest.json"));
  CHECK(std::filesystem::exists(qdcg_dir / r.snapshot_filename));

  Manifest m(qdcg_dir / "manifest.json");
  CHECK(m.snapshots.size() == 1);
  CHECK(m.snapshots.front() == r.snapshot_filename);
  CHECK(m.git_head == "deadbeef");

  std::filesystem::remove_all(repo);
}

TEST_CASE("indexer: build_full is idempotent") {
  auto repo = std::filesystem::temp_directory_path() / "qdcg-idx-test";
  std::filesystem::create_directories(repo);

  auto qdcg_dir = repo / ".qdcg";
  std::filesystem::create_directories(qdcg_dir);

  IndexOptions opts{repo, qdcg_dir, "deadbeef"};

  build_full(opts);
  auto r2 = build_full(opts);
  CHECK(r2.ok);
  CHECK_FALSE(r2.changed); // second build is a no-op

  Manifest m(qdcg_dir / "manifest.json");
  CHECK(m.snapshots.size() == 1); // still one
  std::filesystem::remove_all(repo);
}

/* TODO after full merkle and

TEST_CASE("indexer: build_full prunes to 3") {
}

*/
