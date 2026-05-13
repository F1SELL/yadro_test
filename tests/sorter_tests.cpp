#include <gtest/gtest.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <random>
#include <vector>

#include "file_tape.hpp"
#include "tape_sorter.hpp"

using namespace tape_sort;
namespace fs = std::filesystem;

class TapeSorterTest : public ::testing::Test {
protected:
  void SetUp() override {
    test_dir_ = "test_data";
    fs::create_directories(test_dir_);
    input_file_ = (fs::path(test_dir_) / "input.bin").string();
    output_file_ = (fs::path(test_dir_) / "output.bin").string();
  }

  void TearDown() override {
    fs::remove_all(test_dir_);
  }

  void CreateInputFile(const std::vector<int32_t>& data) {
    std::ofstream out(input_file_, std::ios::binary);
    for (int32_t val : data) {
      out.write(reinterpret_cast<const char*>(&val), sizeof(int32_t));
    }
  }

  void CreateBinaryFile(const std::string& path, const std::vector<int32_t>& data) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    for (int32_t val : data) {
      out.write(reinterpret_cast<const char*>(&val), sizeof(int32_t));
    }
  }

  std::vector<int32_t> ReadOutputFile() {
    std::vector<int32_t> result;
    std::ifstream in(output_file_, std::ios::binary);
    int32_t val;
    while (in.read(reinterpret_cast<char*>(&val), sizeof(int32_t))) {
      result.push_back(val);
    }
    return result;
  }

  std::string test_dir_;
  std::string input_file_;
  std::string output_file_;
};

TEST_F(TapeSorterTest, FileTapeBasicOperations) {
  TapeConfig config;
  std::vector<int32_t> data = {10, 20, 30};
  CreateInputFile(data);

  FileTape tape(input_file_, config);

  ASSERT_TRUE(tape.IsValid());
  EXPECT_EQ(tape.Read(), 10);
  
  tape.MoveNext();
  EXPECT_EQ(tape.Read(), 20);
  
  tape.MoveNext();
  EXPECT_EQ(tape.Read(), 30);
  
  tape.MovePrev();
  EXPECT_EQ(tape.Read(), 20);
  
  tape.Rewind();
  EXPECT_EQ(tape.Read(), 10);
  
  tape.Write(15);
  EXPECT_EQ(tape.Read(), 15);
}

TEST_F(TapeSorterTest, SmallDataSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 16;
  
  std::vector<int32_t> data = {5, 2, 9, 1, 5, 6};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::vector<int32_t> expected = {1, 2, 5, 5, 6, 9};
  std::vector<int32_t> result = ReadOutputFile();

  EXPECT_EQ(result, expected);
}

TEST_F(TapeSorterTest, LargeRandomDataSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 1024;
  
  std::vector<int32_t> data;
  std::mt19937 gen(42);
  std::uniform_int_distribution<int32_t> dist(-10000, 10000);
  
  for (int i = 0; i < 1000; ++i) {
    data.push_back(dist(gen));
  }
  
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  std::vector<int32_t> result = ReadOutputFile();

  EXPECT_EQ(result, data);
}

TEST_F(TapeSorterTest, EmptyInputSorting) {
  TapeConfig config;
  std::vector<int32_t> data = {};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::vector<int32_t> result = ReadOutputFile();

  EXPECT_TRUE(result.empty());
}

TEST_F(TapeSorterTest, FileTapeEmptyFileReadThrows) {
  TapeConfig config;
  CreateInputFile({});

  FileTape tape(input_file_, config);
  EXPECT_FALSE(tape.IsValid());
  EXPECT_THROW(tape.Read(), std::out_of_range);
  EXPECT_THROW(tape.MovePrev(), std::out_of_range);
}

TEST_F(TapeSorterTest, FileTapeMoveNextBeyondEndInvalid) {
  TapeConfig config;
  CreateInputFile({1, 2});

  FileTape tape(input_file_, config);
  EXPECT_EQ(tape.Read(), 1);
  tape.MoveNext();
  EXPECT_EQ(tape.Read(), 2);

  tape.MoveNext();
  EXPECT_FALSE(tape.IsValid());
  EXPECT_THROW(tape.Read(), std::out_of_range);
}

TEST_F(TapeSorterTest, FileTapeWriteExtendsAndOverwrites) {
  TapeConfig config;
  CreateInputFile({7});

  FileTape tape(input_file_, config);
  tape.Write(42);
  tape.Rewind();
  EXPECT_EQ(tape.Read(), 42);

  tape.MoveNext();
  tape.Write(100);
  tape.Rewind();
  tape.MoveNext();
  EXPECT_EQ(tape.Read(), 100);
}

TEST_F(TapeSorterTest, FileTapeOpenMissingFileThrows) {
  TapeConfig config;
  std::string missing = (fs::path(test_dir_) / "missing.bin").string();
  EXPECT_THROW(FileTape tape(missing, config, false), std::runtime_error);
}

TEST_F(TapeSorterTest, SingleElementSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 4;
  std::vector<int32_t> data = {42};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, AlreadySortedDataSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 8;
  std::vector<int32_t> data = {1, 2, 3, 4, 5};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, ReverseSortedDataSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 8;
  std::vector<int32_t> data = {5, 4, 3, 2, 1};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, AllEqualDataSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 8;
  std::vector<int32_t> data = {7, 7, 7, 7, 7, 7};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, ExtremesAndNegativesSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 16;
  std::vector<int32_t> data = {
      std::numeric_limits<int32_t>::max(),
      -1,
      0,
      std::numeric_limits<int32_t>::min(),
      42
  };
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, TinyMemoryLimitManyChunksSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 4;
  std::vector<int32_t> data = {9, 8, 7, 6, 5, 4, 3};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, NonMultipleChunkSizeSorting) {
  TapeConfig config;
  config.memory_limit_bytes = 12;
  std::vector<int32_t> data = {10, 3, 5, 1, 9, 2, 8, 6};
  CreateInputFile(data);

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  EXPECT_EQ(ReadOutputFile(), data);
}

TEST_F(TapeSorterTest, MemoryLimitTooSmallThrows) {
  TapeConfig config;
  config.memory_limit_bytes = 3;
  CreateInputFile({1, 2, 3});

  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  EXPECT_THROW(sorter.Sort(in_tape, out_tape), std::runtime_error);
}

TEST_F(TapeSorterTest, OutputShouldMatchInputLength) {
  TapeConfig config;
  config.memory_limit_bytes = 8;
  std::vector<int32_t> data = {3, 1, 2};
  CreateInputFile(data);

  CreateBinaryFile(output_file_, {9, 9, 9, 9, 9});
  FileTape in_tape(input_file_, config);
  FileTape out_tape(output_file_, config, true, true);

  TapeSorter sorter(config, (fs::path(test_dir_) / "tmp").string());
  sorter.Sort(in_tape, out_tape);

  std::sort(data.begin(), data.end());
  EXPECT_EQ(ReadOutputFile(), data);
}
