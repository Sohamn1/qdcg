#pragma once

#include <cstdint>
#include <stdexcept>

namespace qdcg::core::errors {

struct schema_mismatch : public std::runtime_error {

private:
  std::uint32_t found_;
  std::uint32_t expected_;

public:
  schema_mismatch(std::uint32_t found, std::uint32_t expected)
      : std::runtime_error(
            "schema mismatch: snapshot=" + std::to_string(found) +
            " binary=" + std::to_string(expected)),
        found_(found), expected_(expected) {}

  std::uint32_t found() const noexcept { return found_; }
  std::uint32_t expected() const noexcept { return expected_; }
};

struct snapshot_corrupt : public std::runtime_error {

public:
  explicit snapshot_corrupt(const std::string &what)
      : std::runtime_error("snapshot corrupt: " + what) {}
};

} // namespace qdcg::core::errors
