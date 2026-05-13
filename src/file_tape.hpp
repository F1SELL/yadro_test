#pragma once

#include "config_parser.hpp"
#include "i_tape.hpp"

#include <fstream>
#include <string>

namespace tape_sort {

class FileTape : public ITape {
 public:
  FileTape(const std::string& filepath, const TapeConfig& config,
           bool create_if_not_exists = false, bool truncate = false);
  ~FileTape() override;

  FileTape(const FileTape&) = delete;
  FileTape& operator=(const FileTape&) = delete;

  int32_t Read() const override;
  void Write(int32_t value) override;
  void MoveNext() override;
  void MovePrev() override;
  void Rewind() override;
  bool IsValid() const override;

 private:
  void EmulateDelay(std::chrono::milliseconds delay) const;
  void UpdateSize();

  mutable std::fstream file_;
  std::string filepath_;
  TapeConfig config_;
  size_t current_pos_;
  size_t total_elements_;
};

}  // namespace tape_sort