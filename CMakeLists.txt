cmake_minimum_required(VERSION 3.10)
project(WordHunt CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(src)

set(CORE
    src/wordle.cpp
    src/dynamic_array.cpp
    src/trie.cpp
    src/bitset_index.cpp
    src/dataset.cpp)

add_executable(wordhunt ${CORE} src/main.cpp)
add_executable(benchmark ${CORE} benchmarks/benchmark.cpp)
add_executable(generate_words data_scripts/generate_words.cpp)
add_executable(plot_svg benchmarks/plot_svg.cpp)

if(WIN32)
  target_link_libraries(benchmark psapi)
endif()
