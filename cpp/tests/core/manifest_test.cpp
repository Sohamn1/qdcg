#include "core/errors.hpp"
#include "core/manifest.hpp"

#include <doctest/doctest.h>

#include <fstream>

using namespace qdcg::core;

TEST_CASE("Manifest: round-trip") {
  Manifest m;
  m.git_head = "abc123";
  m.merkle_root = "deadbeef";
  m.built_at = "2025-01-15T10:30:00Z";
  m.snapshots = {"snapshot_xyz.qdcg", "snapshot_abc.qdcg"};

  auto tmp = std::filesystem::temp_directory_path() / "manifest-test.json";
  m.save(tmp);
  Manifest loaded{tmp};
  std::filesystem::remove(tmp);

  CHECK(loaded.format_version == m.format_version);
  CHECK(loaded.git_head == m.git_head);
  CHECK(loaded.merkle_root == m.merkle_root);
  CHECK(loaded.built_at == m.built_at);
  CHECK(loaded.snapshots == m.snapshots);
}

TEST_CASE("Manifest: schema_mismatch on wrong version") {
  auto tmp = std::filesystem::temp_directory_path() / "manifest-bad.json";

  {
    std::ofstream f(tmp);
    f << R"({"format_version": 999, "git_head": "", "merkle_root": "",
                 "built_at": "", "snapshots": []})";
  }

  CHECK_THROWS_AS(Manifest{tmp}, qdcg::core::errors::manifest_mismatch);
  std::filesystem::remove(tmp);
}

TEST_CASE("Manifest: corrupt JSON throws snapshot_corrupt") {
  auto tmp = std::filesystem::temp_directory_path() / "manifest-garbage.json";

  {
    std::ofstream f(tmp);
    f << "not json at all";
  }

  CHECK_THROWS_AS(Manifest{tmp}, qdcg::core::errors::manifest_corrupt);
  std::filesystem::remove(tmp);
}

TEST_CASE("snapshot_filename_from_merkle: deterministic") {
  auto a = snapshot_filename_from_merkle("deadbeefcafebabe");
  auto b = snapshot_filename_from_merkle("deadbeefcafebabe");

  CHECK(a == b);
  CHECK(a == "snapshot_deadbeef.qdcg");
}

TEST_CASE("snapshot_filename_from_merkle: strips sha256 prefix") {
  auto a = snapshot_filename_from_merkle("sha256:DEADBEEFcafebabe");

  CHECK(a == "snapshot_deadbeef.qdcg");
}

TEST_CASE("snapshot_filename_from_merkle: rejects short input") {
  CHECK_THROWS_AS(snapshot_filename_from_merkle("abc"), std::invalid_argument);
}

TEST_CASE("snapshot_filename_from_merkle: rejects non-hex") {
  CHECK_THROWS_AS(snapshot_filename_from_merkle("sha256:zzzzzzzzzz"),
                  std::invalid_argument);
}

TEST_CASE("snapshot_path: joins correctly") {
  auto p = snapshot_path("/tmp/repo/.qdcg", "snapshot_abc.qdcg");
  CHECK(p == "/tmp/repo/.qdcg/snapshot_abc.qdcg");
}

TEST_CASE("snapshot_path: rejects path traversal") {
  CHECK_THROWS_AS(snapshot_path("/tmp/repo/.qdcg", "../etc/passwd"),
                  std::invalid_argument);
  CHECK_THROWS_AS(snapshot_path("/tmp/repo/.qdcg", ".."),
                  std::invalid_argument);
  CHECK_THROWS_AS(snapshot_path("/tmp/repo/.qdcg", ""), std::invalid_argument);
}
