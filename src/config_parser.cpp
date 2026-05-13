#include "config_parser.hpp"

#include <fstream>
#include <sstream>

namespace tape_sort {

TapeConfig ConfigParser::Parse(const std::string& filepath) {
  TapeConfig config;
  std::ifstream file(filepath);
  if (!file.is_open()) {
    return config;
  }

  std::string line;
  while (std::getline(file, line)) {
    std::istringstream is_line(line);
    std::string key;
    if (std::getline(is_line, key, '=')) {
      std::string value;
      if (std::getline(is_line, value)) {
        int int_val = std::stoi(value);
        if (key == "read_delay_ms") {
          config.read_delay = std::chrono::milliseconds(int_val);
        } else if (key == "write_delay_ms") {
          config.write_delay = std::chrono::milliseconds(int_val);
        } else if (key == "move_delay_ms") {
          config.move_delay = std::chrono::milliseconds(int_val);
        } else if (key == "rewind_delay_ms") {
          config.rewind_delay = std::chrono::milliseconds(int_val);
        } else if (key == "memory_limit_bytes") {
          config.memory_limit_bytes = static_cast<size_t>(int_val);
        }
      }
    }
  }
  return config;
}

}  // namespace tape_sort
