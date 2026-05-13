#include "tape_sorter.hpp"
#include "file_tape.hpp"

#include <algorithm>
#include <filesystem>
#include <queue>
#include <stdexcept>

namespace tape_sort {

namespace fs = std::filesystem;

struct HeapNode {
  int32_t value;
  size_t tape_index;

  bool operator>(const HeapNode& other) const {
    return value > other.value;
  }
};

TapeSorter::TapeSorter(const TapeConfig& config, std::string tmp_dir)
    : config_(config), tmp_dir_(std::move(tmp_dir)) {
  CreateTmpDirectory();
}

TapeSorter::~TapeSorter() {
  ClearTmpDirectory();
}

void TapeSorter::Sort(ITape& input, ITape& output) {
  input.Rewind();
  output.Rewind();

  size_t max_elements_in_ram = config_.memory_limit_bytes / sizeof(int32_t);
  if (max_elements_in_ram == 0) {
    throw std::runtime_error("Memory limit is too small to hold even one element.");
  }

  std::vector<int32_t> buffer;
  buffer.reserve(max_elements_in_ram);

  size_t chunk_index = 0;

  while (input.IsValid()) {
    buffer.clear();
    while (input.IsValid() && buffer.size() < max_elements_in_ram) {
      buffer.push_back(input.Read());
      input.MoveNext();
    }

    if (buffer.empty()) {
      break;
    }

    std::sort(buffer.begin(), buffer.end());

    std::string tmp_file = GenerateTmpFilename(chunk_index++);
    auto tmp_tape = std::make_shared<FileTape>(tmp_file, config_, true, true);

    for (int32_t val : buffer) {
      tmp_tape->Write(val);
      tmp_tape->MoveNext();
    }
    tmp_tapes_.push_back(tmp_tape);
  }

  if (tmp_tapes_.empty()) {
    return;
  }

  std::priority_queue<HeapNode, std::vector<HeapNode>, std::greater<>> min_heap;

  for (size_t i = 0; i < tmp_tapes_.size(); ++i) {
    tmp_tapes_[i]->Rewind();
    if (tmp_tapes_[i]->IsValid()) {
      min_heap.push({tmp_tapes_[i]->Read(), i});
    }
  }

  while (!min_heap.empty()) {
    HeapNode current = min_heap.top();
    min_heap.pop();

    output.Write(current.value);
    output.MoveNext();

    auto& tape = tmp_tapes_[current.tape_index];
    tape->MoveNext();
    if (tape->IsValid()) {
      min_heap.push({tape->Read(), current.tape_index});
    }
  }
}

void TapeSorter::CreateTmpDirectory() const {
  if (!fs::exists(tmp_dir_)) {
    fs::create_directories(tmp_dir_);
  }
}

void TapeSorter::ClearTmpDirectory() const {
  const_cast<TapeSorter*>(this)->tmp_tapes_.clear();
  if (fs::exists(tmp_dir_)) {
    fs::remove_all(tmp_dir_);
  }
}

std::string TapeSorter::GenerateTmpFilename(size_t index) const {
  return (fs::path(tmp_dir_) / ("chunk_" + std::to_string(index) + ".bin")).string();
}

}  // namespace tape_sort