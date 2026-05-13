#pragma once

#include <chrono>
#include <string>

namespace tape_sort {

struct TapeConfig {
  std::chrono::milliseconds read_delay{0};
  std::chrono::milliseconds write_delay{0};
  std::chrono::milliseconds move_delay{0};
  std::chrono::milliseconds rewind_delay{0};
  size_t memory_limit_bytes{1024 * 1024};
};

class ConfigParser {
 public:
  static TapeConfig Parse(const std::string& filepath);
};

}  // namespace tape_sort