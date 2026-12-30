cmake_minimum_required(VERSION 3.14)
project(book CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(book src/main.cpp src/engine.cpp src/parser.cpp src/utils.cpp)
target_include_directories(book PRIVATE include)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

add_executable(tests tests/test_book.cpp tests/test_parser.cpp src/engine.cpp 
               src/parser.cpp)

add_executable(bench bench/benchmark.cpp src/engine.cpp src/utils.cpp)
target_include_directories(bench PRIVATE include)
  
# test for memory errors:
# target_compile_options(tests PRIVATE -fsanitize=address -g)
# target_link_options(tests PRIVATE -fsanitize=address)

target_include_directories(tests PRIVATE include)
target_link_libraries(tests PRIVATE GTest::gtest_main)
