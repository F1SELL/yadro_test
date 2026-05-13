cmake_minimum_required(VERSION 4.0)
project(TapeSorter VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic -Werror")

enable_testing()

include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

add_library(core_lib
        src/config_parser.cpp
        src/file_tape.cpp
        src/tape_sorter.cpp
)
target_include_directories(core_lib PUBLIC src)

add_executable(tape_sorter src/main.cpp)
target_link_libraries(tape_sorter PRIVATE core_lib)

add_executable(tape_sorter_tests tests/sorter_tests.cpp)
target_link_libraries(tape_sorter_tests PRIVATE core_lib gtest_main gtest)

include(GoogleTest)
gtest_discover_tests(tape_sorter_tests)