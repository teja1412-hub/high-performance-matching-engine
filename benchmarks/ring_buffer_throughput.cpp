#include <thread>
#include <chrono>
#include <memory>
#include <iostream>
#include "spsc_ring_buffer.h"

// Manual concurrent throughput measurement, run as its own standalone executable (not through Google Benchmark's harness).
//
// Why? GTest's calibration loop assumes fast, repeatable iterations, and gave inconsistent/wrong results (a heavy,
// thread-spawning body inside the timed loop confused it). Manual chrono timing was cross-checked against Google Benchmark's single-threaded result
// and produces consistent, reproducible numbers -- same approach main.cpp uses.
int main() {
    constexpr size_t CAPACITY = 262144;
    constexpr size_t NUM_MESSAGES = 10'000'000;

    // Heap-allocated: sizeof(SPSCRingBuffer<size_t, 262144>) ~= 2MB.
    // At larger capacities this would overflow the default 8MB stack if
    // declared as a plain local -- always heap-allocate large ring buffers.
    auto buffer_ptr = std::make_unique<SPSCRingBuffer<size_t, CAPACITY>>();
    auto& buffer = *buffer_ptr;

    auto start = std::chrono::high_resolution_clock::now();

    std::thread producer([&]() {
        for (size_t i = 0; i < NUM_MESSAGES; i++) {
            while (!buffer.tryPush(i)) {}
        }
    });

    std::thread consumer([&]() {
        size_t out;
        for (size_t i = 0; i < NUM_MESSAGES; i++) {
            while (!buffer.tryPop(&out)) {}
        }
    });

    producer.join();
    consumer.join();

    auto end = std::chrono::high_resolution_clock::now();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

    std::cout << "Concurrent throughput (capacity=" << CAPACITY << "): "
              << us << " us for " << NUM_MESSAGES << " items\n";
    std::cout << "Items/sec: " << (NUM_MESSAGES * 1000000.0 / us) << "\n";
    std::cout << "ns/op: " << (us * 1000.0 / NUM_MESSAGES) << "\n";

    return 0;
}