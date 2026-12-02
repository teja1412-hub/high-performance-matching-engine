# High-Performance Matching Engine

A high-performance Limit Order Book and matching engine in C++17, with a lock-free SPSC ring buffer for decoupling market data ingestion from order matching, designed to mirror the core architecture of real-world HFT systems.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![CMake](https://img.shields.io/badge/CMake-3.15+-green)
![Linux](https://img.shields.io/badge/Platform-Linux-lightgrey)
![Google Benchmark](https://img.shields.io/badge/Benchmark-Google_Benchmark-orange)
![Google Test](https://img.shields.io/badge/Tests-Google_Test-success)

## Tech Stack

| Component | Technology |
|---|---|
| Language | C++17 |
| Build System | CMake 3.15+ |
| Testing | Google Test |
| Benchmarking | Google Benchmark |
| Platform | Linux |

## Architecture

The engine mirrors the three-layer architecture of real exchange matching systems:

```mermaid
graph TD
    A[Incoming Order] --> B[OrderBook]
    B --> C[Master Map\nunordered_map - O1 lookup]
    B --> D[Buy Side\nstd::map descending]
    B --> E[Ask Side\nstd::map ascending]
    D --> F[Price Level DLL]
    E --> F
    F --> G[Match Engine]
    G --> H[Fill Records\nstd::vector]
    G --> I[Memory Pool\npre-allocated vector of Nodes]
```

### Core Components

**Master Map** - `std::unordered_map<order_id, OrderEntry>` providing O(1) order lookup for cancellations and modifications.

**Price Level Maps** - Two `std::map` instances (buy side descending, ask side ascending) mapping price to a doubly linked list of orders. Best bid and best ask are always at `begin()`.

**Doubly Linked List per Price Level** - Maintains price-time priority within each price level. O(1) insertion at tail, O(1) removal anywhere via direct node pointer stored in master map.

**Memory Pool** - Pre-allocated `std::vector<Node>` with a free list stack. Eliminates heap allocation in the hot path - node allocation is O(1) array index lookup with no `malloc` calls during order processing.

**Fill Records** - Append-only `std::vector<Fill>` recording every matched trade with buyer ID, seller ID, price, quantity, and nanosecond timestamp.

## Design Decisions

### Why a Doubly Linked List instead of std::queue?

`std::queue` doesn't support O(1) random removal - cancelling an order buried in the middle requires O(n) traversal. The DLL solves this by storing a direct pointer to each order's node in the master map. Cancellation becomes:

1. O(1) lookup in master map → get node pointer
2. O(1) DLL removal via prev/next pointer stitching
3. O(1) master map erase

Total cancellation complexity: **O(1)**.

### Why std::map for price levels?

Price levels must always be sorted - the matching engine needs instant access to the best bid (highest buy price) and best ask (lowest sell price). `std::map` maintains sorted order automatically and provides O(log n) insertion and `begin()` access to the best price.

The buy side uses `std::greater<uint64_t>` as comparator so highest price is at `begin()`.

### Why std::unordered_map for the master map?

Order lookup by ID (for cancellations) needs to be as fast as possible. `std::unordered_map` provides average O(1) lookup vs `std::map`'s O(log n). Order IDs don't need to be sorted - only prices do.

### Why a Memory Pool?

Each `new` call involves:
- Heap allocator lock contention
- Unpredictable latency (50-500ns depending on heap state)
- Cache-unfriendly scattered allocations

The memory pool pre-allocates a contiguous block of 1,000,000 nodes at startup. During order processing, `allocateNode` simply pops an index from a free list stack - no heap allocation, no locks, predictable O(1) latency.

### Price Storage

All prices are stored as integers in paise (smallest currency unit) to avoid floating point rounding errors. `0.1 + 0.2 != 0.3` in IEEE 754 - unacceptable in financial systems.

### Fill Price Determination

When two orders match, the fill price is the **resting order's price** - the order that was already in the book. The incoming aggressor order receives price improvement if their limit was better than the resting price. This mirrors real exchange behavior.

## Benchmark Results

Benchmarked on Linux (WSL2) with Google Benchmark. Compiled with `-O3`.

**System:** 20 x 2803.2 MHz CPUs, L1-D 48KiB, L2 1280KiB, L3 24576KiB  
**Load average during benchmark:** 0.08 (system idle - minimal interference)

```
-------------------------------------------------------------
Benchmark                   Time             CPU   Iterations
-------------------------------------------------------------
BM_AddOrder               436 ns          437 ns      1661564
BM_CancelOrder            423 ns          426 ns      1348715
BM_MatchOrder             434 ns          426 ns      1665980
BM_MatchThroughput        347 ns          347 ns      1873400 items_per_second=2.88M/s
```

**Key result: 2.88 million matches/second (347ns per match) on a single thread.**

Note: `BM_AddOrder`, `BM_CancelOrder`, and `BM_MatchOrder` include `PauseTiming/ResumeTiming` 
overhead (~100-200ns) inherent to Google Benchmark's state reset mechanism. 
`BM_MatchThroughput` is the cleanest measurement - no pause overhead.

### Primary Bottleneck

Current bottleneck is `std::map` O(log n) price level lookup. Replacing with a flat array indexed by price tick would reduce this to O(1) access.

## Time Complexity

| Operation | Complexity | Notes |
|---|---|---|
| `addOrder` | O(log n) | Dominated by `std::map` price level insertion |
| `cancelOrder` | O(1) | DLL removal via direct node pointer + hash map erase |
| `matchOrder` | O(k log n) | k = number of price levels crossed |
| `allocateNode` | O(1) | Free list stack pop |
| `deallocateNode` | O(1) | Free list stack push |

Where n = number of distinct price levels, k = number of price levels walked during matching.

## Build

### Prerequisites
- CMake 3.15+
- GCC 13+ or Clang 18+
- Google Benchmark (built from source, Release mode)
- Google Test

```bash
# Clone the repository
git clone https://github.com/teja1412-hub/high-performance-matching-engine.git
cd high-performance-matching-engine

# Build
mkdir build && cd build
cmake ..
make
```

### Run the demo
```bash
./matching_engine
```

### Run tests
```bash
./tests
```

### Run benchmarks
```bash
./benchmarks
```

## Lock-Free SPSC Ring Buffer

A single-producer single-consumer lock-free queue (`include/spsc_ring_buffer.h`), built to
decouple market data ingestion (producer thread) from order matching (consumer thread)
without locks or blocking.

### Design
- **Fixed-size `std::array<T, Capacity>`** with no heap allocation. Capacity must be a power
  of 2 (enforced via `static_assert`) so slot addressing is a bitmask (`index & (Capacity-1)`)
  instead of a modulo.
- **Unbounded monotonic indices:** `write_index_` and `read_index_` only ever increase.
  Full = `write - read == Capacity`, empty = `write == read`. This resolves the classic
  full/empty ambiguity of circular buffers without wasting a slot. With 64-bit indices,
  overflow would take thousands of years at current throughput.
- **Single writer per index:** only the producer writes `write_index_` and only the consumer
  writes `read_index_`, so no CAS loops are needed.
- **Cache-line alignment:** each index is `alignas(64)` to prevent false sharing between
  the producer's and consumer's hot variables.

### Memory ordering
- The producer writes the slot, then publishes it with a `release` store to `write_index_`.
- The consumer `acquire`-loads `write_index_` before reading the slot, which guarantees it
  sees the fully written data.
- The same pairing in reverse (`release` on `read_index_`, `acquire` in the producer) prevents
  the producer from overwriting a slot before the consumer has finished reading it.
- Each thread reads its *own* index with `relaxed`, since no other thread writes it.
- `seq_cst` would also be correct, but it enforces a global order that this handoff doesn't need.

### Benchmarks
Linux (WSL2), `-O3`, 20 x 2.8 GHz, L2 1280 KiB, L3 24576 KiB.

| Benchmark | Result |
|---|---|
| Single-threaded push+pop (Google Benchmark) | 1.56 ns/op, ~649M ops/sec |
| Two-thread throughput (capacity 262144, 10M items, wall-clock) | 4.26 ns/op, ~235M items/sec |

The two-thread figure is throughput (total time / items), not per-message latency. A
multi-threaded body proved unstable under Google Benchmark's harness, so concurrent
throughput is measured with a standalone `std::chrono` harness (`benchmarks/ring_buffer_throughput.cpp`).

### Correctness
`ring_buffer_concurrent_test` pushes 10M sequential values through a 1024-slot buffer
and verifies the consumer receives every value, in order, with no loss or corruption.
`ring_buffer_manual_test` covers full/empty edge cases single-threaded.

### Planned improvements
- **Align `buffer_` to a cache line.** It currently starts on the same line as `read_index_`.
- **Cached indices.** Each side keeps a local copy of the other's index and reloads it only
  when the buffer appears full or empty, cutting cross-core cache-line traffic.
- **Pinned-core benchmarking** (same-core vs cross-core) and per-message latency measurement.

## Known Limitations

- **Price level storage:** `std::map` uses a red-black tree - O(log n) insertion 
  and lookup. Production systems use a flat array indexed by price tick for O(1) access, 
  requiring known tick size upfront.

- **Master map allocator:** `std::unordered_map` uses the default heap allocator 
  per insertion. A custom open-addressing hash map with a pool allocator would 
  eliminate this overhead.

- **Pipeline integration in progress:** the ring buffer and matching engine are each built
  and verified independently. Integration design: the producer copies raw message bytes
  into the buffer; the consumer pops, reinterprets them as an `Order` with no copy, and
  dispatches to `addOrder`/`cancelOrder` based on an `Op` tag. Merging this into the
  pipeline is the next step.

- **Fixed pool size:** Node pool is pre-allocated at 1,000,000 slots. Orders are 
  rejected if pool is exhausted. Production systems size the pool based on 
  maximum expected order book depth from exchange specifications.
