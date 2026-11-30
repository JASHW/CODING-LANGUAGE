# C++ HFT learning project

This is a small, offline market-data replay exercise. It demonstrates a basic limit order book, a simple top-of-book imbalance signal, and event-processing latency measurement. It does not connect to an exchange, send orders, or model fills.

## Build and run

From the repository root:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic cpp/hft/main.cpp -o /tmp/hft_demo
/tmp/hft_demo
```

The sample uses integer price ticks (so prices stay exact) and updates aggregate quantity at each price level. `order_book.hpp` maintains bids from highest to lowest and asks from lowest to highest. `strategy.hpp` calculates a normalized top-level quantity imbalance and emits a buy, sell, or flat signal.

## Walkthrough

1. Read `order_book.hpp`: each event replaces or removes one aggregate price level. The best bid and ask are the first entries in their ordered maps.
2. Read `strategy.hpp`: imbalance is `(bid quantity - ask quantity) / total quantity`. A threshold converts that value into a directional signal.
3. Read `main.cpp`: replay a fixed sequence of market-data updates, evaluate the strategy, and report p50 and p99 processing time.
4. Change the event sequence or threshold and observe how the book and signals change.
5. Add correctness checks and a replayable input file before attempting performance optimizations.

## Important limits

This is a teaching baseline, not production HFT software. A `std::map` allocates nodes and does not represent individual orders or queue priority. The tiny replay is far too small for meaningful latency conclusions; clock reads, compiler settings, CPU scheduling, and machine load all affect the numbers. Measure realistic workloads and profile before changing data structures. Never interpret the sample signals as investment advice or route them to a live venue.

## Next milestones

- Add deterministic unit tests for insert, update, delete, empty-side, and invalid crossed-book cases.
- Support per-order IDs and price-time priority, then test matching and partial fills in a simulated exchange.
- Load timestamped event files and report throughput, p50, p99, and p99.9 over a large replay.
- Profile the baseline, then compare a contiguous price-level representation or preallocated structure against `std::map`.
- Explore Linux CPU pinning and network queues only after correctness and measurement are solid.
