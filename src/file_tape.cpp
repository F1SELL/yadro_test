#include "file_tape.hpp"

#include <stdexcept>
#include <thread>

namespace tape_sort {

FileTape::FileTape(const std::string& filepath, const TapeConfig& config,
                   bool create_if_not_exists, bool truncate)
    : filepath_(filepath), config_(config), current_pos_(0), total_elements_(0) {

  if (truncate) {
    file_.open(filepath, std::ios::in | std::ios::out | std::ios::trunc | std::ios::binary);
  } else {
    if (create_if_not_exists) {
      std::ofstream touch(filepath, std::ios::app | std::ios::binary);
    }
    file_.open(filepath, std::ios::in | std::ios::out | std::ios::binary);
  }

  if (!file_.is_open()) {
    throw std::runtime_error("Failed to open tape file: " + filepath);
  }

  UpdateSize();
}

FileTape::~FileTape() {
  if (file_.is_open()) {
    file_.close();
  }
}

int32_t FileTape::Read() const {
  if (!IsValid()) {
    throw std::out_of_range("Attempt to read beyond tape limits.");
  }
  EmulateDelay(config_.read_delay);

  int32_t value = 0;
  file_.clear();
  file_.seekg(current_pos_ * sizeof(int32_t), std::ios::beg);
  file_.read(reinterpret_cast<char*>(&value), sizeof(int32_t));
  return value;
}

void FileTape::Write(int32_t value) {
  EmulateDelay(config_.write_delay);

  file_.clear();
  file_.seekp(current_pos_ * sizeof(int32_t), std::ios::beg);
  file_.write(reinterpret_cast<const char*>(&value), sizeof(int32_t));
  file_.flush();

  if (current_pos_ >= total_elements_) {
    total_elements_ = current_pos_ + 1;
  }
}

void FileTape::MoveNext() {
  EmulateDelay(config_.move_delay);
  current_pos_++;
}

void FileTape::MovePrev() {
  EmulateDelay(config_.move_delay);
  if (current_pos_ > 0) {
    current_pos_--;
  } else {
    throw std::out_of_range("Attempt to move before the beginning of the tape.");
  }
}

void FileTape::Rewind() {
  EmulateDelay(config_.rewind_delay);
  current_pos_ = 0;
}

bool FileTape::IsValid() const {
  return current_pos_ < total_elements_;
}

void FileTape::EmulateDelay(std::chrono::milliseconds delay) const {
  if (delay.count() > 0) {
    std::this_thread::sleep_for(delay);
  }
}

void FileTape::UpdateSize() {
  file_.clear();
  file_.seekg(0, std::ios::end);
  std::streampos size = file_.tellg();
  total_elements_ = static_cast<size_t>(size) / sizeof(int32_t);
  file_.seekg(0, std::ios::beg);
}
}  // namespace tape_sort