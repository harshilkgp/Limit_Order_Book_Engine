cmake_minimum_required(VERSION 3.20)
project(lob_engine CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")

add_library(lob_core src/order_book.cpp)
target_include_directories(lob_core PUBLIC include)

add_executable(main src/main.cpp)
target_link_libraries(main lob_core)

add_executable(bench_book bench/bench_book.cpp)
target_link_libraries(bench_book lob_core)
target_compile_options(bench_book PRIVATE -O3 -march=native)

add_executable(latency_bench bench/latency_bench.cpp)
target_link_libraries(latency_bench lob_core)
target_compile_options(latency_bench PRIVATE -O3 -march=native)
target_link_libraries(latency_bench lob_core winmm)