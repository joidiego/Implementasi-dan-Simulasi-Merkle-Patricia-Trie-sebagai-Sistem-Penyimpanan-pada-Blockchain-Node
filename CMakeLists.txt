cmake_minimum_required(VERSION 3.14)
project(MPT CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread")

include_directories(include)

add_executable(mpt_example examples/main.cpp)
add_executable(mpt_test tests/unit_tests.cpp)
add_executable(mpt_bench benchmarks/microbench.cpp)