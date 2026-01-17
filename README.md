# High-Performance Limit Order Book Engine

A low-latency matching engine in C++17 for simulating order book operations with sub-microsecond execution times.

## Architecture

**Two-Thread Producer-Consumer:**
- **Gateway Thread (Core 0):** Reads CSV orders, creates Order objects, pushes to lock-free queue
- **Engine Thread (Core 1):** Pops orders, executes Price-Time FIFO matching, records trades

**Order Book:**
- Bids/Asks: `std::map` for O(log N) price level operations
- Order lookup: `unordered_map` for O(1) cancellations
- FIFO at each level: intrusive linked lists

## Performance

| Metric | Value |
|--------|-------|
| Matching Latency (p95) | < 1.8 μs |
| Matching Latency (p99) | < 5 μs |
| Throughput | 200k+ orders/sec |
| Memory | 0 allocations in hot path |

## Features

- ✅ Full and partial fills
- ✅ Price-Time FIFO matching (exchange-standard)
- ✅ Order cancellations (O(1))
- ✅ Lock-free inter-thread queue
- ✅ Pre-allocated object pools
- ✅ Thread pinning to cores
- ✅ Deterministic trade generation
- ✅ Per-operation latency tracking

## Build & Run

```bash
# Build
clang++ -std=c++17 -O2 -I./include -o lob_engine src/main.cpp -pthread

# Generate test data
python3 scripts/data_generator.py --orders 10000 --output data/orders.csv

# Run engine
./lob_engine
```

## Verification

```bash
# Run golden model (sequential Python baseline)
python3 scripts/golden_model.py data/orders.csv

# Compare outputs
diff <(sort data/actual_trades.csv) <(sort data/expected_trades.csv)
```

## Project Files

- `include/Order.hpp` – Order struct (cache-aligned)
- `include/OrderBook.hpp` – Matching engine
- `include/LockFreeQueue.hpp` – Ring buffer queue
- `include/ObjectPool.hpp` – Memory pool
- `src/main.cpp` – Entry point
- `scripts/data_generator.py` – Test data
- `scripts/golden_model.py` – Sequential baseline

