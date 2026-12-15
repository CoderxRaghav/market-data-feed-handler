# Market Data Feed Handler & Event-Driven Backtester

A C++20 market data pipeline: it parses a binary exchange-style feed with zero-copy decoding, rebuilds a limit order book, and replays the stream through an event-driven backtester.

```
feed.bin ──mmap──> parser ──events──> book builder ──> backtester (strategy, fills, PnL)
```

## Components

| Component | File | What it does |
|---|---|---|
| Wire format | `include/feed/messages.hpp` | 5 packed, fixed-size messages (Add, Cancel, Execute, Replace, Trade) with `static_assert` size checks; prices are integer ticks |
| Parser | `include/feed/parser.hpp` | Zero-copy: walks the mmap'd bytes and casts straight to structs; template handler (no virtual calls); detects truncated and unknown messages |
| Book builder | `include/feed/book_builder.hpp` | Applies feed events to the order book (add, cancel, partial execute, replace) and counts inconsistencies |
| Order book | `include/order_book.hpp`, `src/order_book.cpp` | Price-time priority book from my [Limit Order Book project](https://github.com/CoderxRaghav/Limit-order-book-and-matching-engine), extended with `reduce()` and `find()` |
| Backtester | `include/bt/backtester.hpp` | Event-driven: every message updates the book, then the strategy sets quotes; trade prints are checked against those quotes for fills |
| Feed generator | `tools/gen_feed.py` | Synthetic feed generator with a seed; keeps the book uncrossed |

## Results

Machine: 12 logical CPUs at ~2.5 GHz, WSL2 Ubuntu, Release build, 1,119,411 messages (29 MB).

| Benchmark | Time | Throughput |
|---|---|---|
| Parse only (trivial handler, file in RAM) | 12.5 ms | 89.6M msgs/s (2.2 GiB/s) |
| Parse + order book rebuild | 268 ms | 4.18M msgs/s |
| Full backtest (parse + book + strategy + fills) | 0.25 s | 4.41M msgs/s |

**Bottleneck:** the parser costs about 11 ns per message. About 95% of the pipeline time is the order book (`std::list` + `std::map` + `unordered_map`, one heap allocation per add, cache misses with ~300k live orders). A flat-array or pool-allocated book is the obvious next optimization.

## Correctness

- 6 GoogleTest tests: wire format round trip, parser (mixed stream, truncation, unknown type), book builder (add/execute/replace/cancel), backtester fill accounting
- Full replay: 0 parse errors, 0 book errors, book stays uncrossed
- ASan + UBSan: all tests and the full 1.1M-message replay run clean, with results identical to the Release build

## Build and run

```bash
python3 tools/gen_feed.py 1000000        # writes feed.bin
cmake -S . -B build && cmake --build build
ctest --test-dir build                   # unit tests
./build/replay feed.bin                  # rebuild the book from the feed
./build/bench                            # Google Benchmark
./build/backtest feed.bin                # run the backtester
```

## Limitations

- **The feed is synthetic.** Prices follow a random walk, so the backtest PnL has no meaning as strategy performance; the backtester is a framework demo.
- **Optimistic fill model:** no queue position, and any trade print at or through a quote fills it. No latency or fees simulated.
- The parser assumes a little-endian host (x86) and casts packed structs directly.
- Single-threaded, single instrument.

## Possible next steps

Queue-position-aware fill model, order and market-data latency simulation, a real ITCH-style feed, a faster order book, multi-instrument support.