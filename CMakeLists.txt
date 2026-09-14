cmake_minimum_required(VERSION 3.15)
project(MatchingEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(include)

# Main executables
add_executable(matching_engine
    main.cpp
    src/order_book.cpp
)

# Tests
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

add_executable(tests
    tests/order_book_test.cpp
    src/order_book.cpp
)

target_link_libraries(tests
    GTest::GTest
    GTest::Main
)

# Ring Buffer single-thread tests
add_executable(ring_buffer_manual_test
    src/ring_buffer_manual_test.cpp
)
target_link_libraries(ring_buffer_manual_test pthread)

# Ring bUffer concurrency tests
add_executable(ring_buffer_concurrent_test
    src/ring_buffer_concurrent_test.cpp
)
target_link_libraries(ring_buffer_concurrent_test pthread)
target_compile_options(ring_buffer_concurrent_test PRIVATE -O2)

# Benchmarks
find_package(benchmark REQUIRED)

add_executable(benchmarks
    benchmarks/bench_order_book.cpp
    src/order_book.cpp
)

target_link_libraries(benchmarks
    benchmark::benchmark
    benchmark::benchmark_main
)

target_compile_options(benchmarks PRIVATE -O3)

add_executable(bench_ring_buffer
    benchmarks/bench_ring_buffer.cpp
)
target_link_libraries(bench_ring_buffer
    benchmark::benchmark
    benchmark::benchmark_main
    pthread
)
target_compile_options(bench_ring_buffer PRIVATE -O3)

add_executable(ring_buffer_throughput
    benchmarks/ring_buffer_throughput.cpp
)
target_link_libraries(ring_buffer_throughput pthread)
target_compile_options(ring_buffer_throughput PRIVATE -O3)