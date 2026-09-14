#include <benchmark/benchmark.h>
#include <thread>
#include "spsc_ring_buffer.h"

// Measures raw single-threaded push+pop latency
static void BM_PushPop_SingleThreaded(benchmark::State& state) {
    SPSCRingBuffer<size_t, 1024> buffer;
    size_t val = 0;
    size_t out;
    for (auto _ : state) {
        buffer.tryPush(val);
        buffer.tryPop(&out);
        benchmark::DoNotOptimize(out);  // stops compiler from optimizing the "unused" result away
        val++;
    }
    state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_PushPop_SingleThreaded);

BENCHMARK_MAIN();