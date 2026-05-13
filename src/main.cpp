#include "config_parser.hpp"
#include "file_tape.hpp"
#include "tape_sorter.hpp"

#include <iostream>

using namespace tape_sort;

int main(int argc, char* argv[]) {
  if (argc < 3) {
    std::cerr << "Usage: " << argv[0] << " <input_file> <output_file> [config_file]" << std::endl;
    return 1;
  }

  std::string input_file = argv[1];
  std::string output_file = argv[2];
  std::string config_file = (argc >= 4) ? argv[3] : "config.ini";

  try {
    TapeConfig config = ConfigParser::Parse(config_file);

    FileTape input_tape(input_file, config, false);
    FileTape output_tape(output_file, config, true, true);

    TapeSorter sorter(config, "tmp");

    std::cout << "Sorting started..." << std::endl;
    sorter.Sort(input_tape, output_tape);
    std::cout << "Sorting successfully finished." << std::endl;

  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}