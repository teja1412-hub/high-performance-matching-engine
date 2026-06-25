#include <benchmark/benchmark.h>
#include "order_book.h"

// Measures pure addOrder latency — no matching
static void BM_AddOrder(benchmark::State& state){
    OrderBook book;
    uint64_t id = 0;
    for (auto _ : state){
        id = book.addOrder(100, 50, Side::BUY);
        benchmark::DoNotOptimize(id);
        state.PauseTiming();
        book.cancelOrder(id);
        state.ResumeTiming();
    }
}
BENCHMARK(BM_AddOrder);

// Measures cancelOrder latency
static void BM_CancelOrder(benchmark::State& state){
    OrderBook book;
    uint64_t id = book.addOrder(100, 50, Side::BUY);
    for (auto _ : state){
        book.cancelOrder(id);
        state.PauseTiming();
        id = book.addOrder(100, 50, Side::BUY);
        state.ResumeTiming();
    }
}
BENCHMARK(BM_CancelOrder);

// Measures single match latency
static void BM_MatchOrder(benchmark::State& state){
    OrderBook book;
    for (auto _ : state){
        benchmark::DoNotOptimize(book.addOrder(200, 50, Side::BUY));
        state.PauseTiming();
        book.addOrder(100, 50, Side::SELL);
        state.ResumeTiming();
    }
}
BENCHMARK(BM_MatchOrder);

// Measures matching throughput — walks book across 100 price levels
static void BM_MatchThroughput(benchmark::State& state){
    OrderBook book;
    while (state.KeepRunningBatch(100)){
        state.PauseTiming();
        for (int i = 0; i < 100; i++){
            book.addOrder(100 + i, 10, Side::SELL);
        }
        state.ResumeTiming();

        for (int i = 0; i < 100; i++){
            benchmark::DoNotOptimize(book.addOrder(200, 10, Side::BUY));
        }
    }
    state.SetItemsProcessed(state.iterations());
}
BENCHMARK(BM_MatchThroughput);