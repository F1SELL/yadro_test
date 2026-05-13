#pragma once

#include "config_parser.hpp"
#include "i_tape.hpp"

#include <memory>
#include <string>
#include <vector>

namespace tape_sort {

class TapeSorter {
 public:
  TapeSorter(const TapeConfig& config, std::string tmp_dir = "tmp");
  ~TapeSorter();

  void Sort(ITape& input, ITape& output);

 private:
  void CreateTmpDirectory() const;
  void ClearTmpDirectory() const;

  std::string GenerateTmpFilename(size_t index) const;

  TapeConfig config_;
  std::string tmp_dir_;
  std::vector<std::shared_ptr<ITape>> tmp_tapes_;
};

}  // namespace tape_sort