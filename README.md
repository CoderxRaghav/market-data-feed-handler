<div align="center">

<img src="assets/banner.svg" alt="Market Data Feed Handler and Event-Driven Backtester" width="100%"/>

<br/>

<img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++20"/>
<img src="https://img.shields.io/badge/CMake-build-064F8C?style=for-the-badge&logo=cmake&logoColor=white" alt="CMake"/>
<img src="https://img.shields.io/badge/tests-6%20passing-22c55e?style=for-the-badge" alt="Tests"/>
<img src="https://img.shields.io/badge/ASan%20%2B%20UBSan-clean-a78bfa?style=for-the-badge" alt="Sanitizers"/>
<img src="https://img.shields.io/badge/Python-feed%20generator-3776AB?style=for-the-badge&logo=python&logoColor=white" alt="Python"/>

<br/><br/>

<a href="#how-it-works"><b>How it works</b></a> &nbsp;·&nbsp;
<a href="#benchmarks"><b>Benchmarks</b></a> &nbsp;·&nbsp;
<a href="#correctness"><b>Correctness</b></a> &nbsp;·&nbsp;
<a href="#quick-start"><b>Quick start</b></a> &nbsp;·&nbsp;
<a href="#limitations"><b>Limitations</b></a>

<br/><br/>

<img src="assets/stats.svg" alt="Key numbers" width="100%"/>

</div>

<br/>

A C++20 market data pipeline. It parses a binary exchange-style feed with zero-copy decoding, rebuilds a limit order book from the events, and replays the stream through an event-driven backtester.

<img src="assets/divider.svg" width="100%" height="4" alt=""/>

## How it works

<img src="assets/pipeline.svg" alt="Pipeline diagram" width="100%"/>

| Component | File | What it does |
|---|---|---|
| **Wire format** | `include/feed/messages.hpp` | 5 packed, fixed-size messages (Add, Cancel, Execute, Replace, Trade) with `static_assert` size checks; prices are integer ticks |
| **Parser** | `include/feed/parser.hpp` | Walks the mmap'd bytes and casts straight to structs; template handler (no virtual calls); detects truncated and unknown messages |
| **Book builder** | `include/feed/book_builder.hpp` | Applies feed events to the order book (add, cancel, partial execute, replace) and counts inconsistencies |
| **Order book** | `include/order_book.hpp`, `src/order_book.cpp` | Price-time priority book from my [Limit Order Book project](https://github.com/CoderxRaghav/Limit-order-book-and-matching-engine), extended with `reduce()` and `find()` |
| **Backtester** | `include/bt/backtester.hpp` | Every message updates the book, then the strategy sets quotes; trade prints are checked against those quotes for fills |
| **Feed generator** | `tools/gen_feed.py` | Seeded synthetic feed generator that keeps the book uncrossed |

<img src="assets/divider.svg" width="100%" height="4" alt=""/>

## Benchmarks

Machine: 12 logical CPUs at ~2.5 GHz, WSL2 Ubuntu, Release build, 1,119,411 messages (29 MB).

| Benchmark | Time | Throughput |
|---|---|---|
| Parse only (trivial handler, file in RAM) | 12.5 ms | **89.6M msgs/s** (2.2 GiB/s) |
| Parse + order book rebuild | 268 ms | **4.18M msgs/s** |
| Full backtest (parse + book + strategy + fills) | 0.25 s | **4.41M msgs/s** |

> [!NOTE]
> **Bottleneck:** the parser costs about 11 ns per message, and about 95% of the pipeline time is the order book (`std::list` + `std::map` + `unordered_map`, one heap allocation per add, cache misses with ~300k live orders). A flat-array or pool-allocated book is the obvious next optimization.

<img src="assets/divider.svg" width="100%" height="4" alt=""/>

## Correctness

- **6 GoogleTest tests:** wire format round trip, parser (mixed stream, truncation, unknown type), book builder (add / execute / replace / cancel), backtester fill accounting
- **Full replay:** 0 parse errors, 0 book errors, book stays uncrossed
- **ASan + UBSan:** all tests and the full 1.1M-message replay run clean, with results identical to the Release build

<img src="assets/divider.svg" width="100%" height="4" alt=""/>

## Quick start

```bash
python3 tools/gen_feed.py 1000000        # writes feed.bin
cmake -S . -B build && cmake --build build
ctest --test-dir build                   # unit tests
./build/replay feed.bin                  # rebuild the book from the feed
./build/bench                            # Google Benchmark
./build/backtest feed.bin                # run the backtester
```

<img src="assets/divider.svg" width="100%" height="4" alt=""/>

## Limitations

> [!WARNING]
> - **The feed is synthetic.** Prices follow a random walk, so the backtest PnL has no meaning as strategy performance; the backtester is a framework demo.
> - **Optimistic fill model:** no queue position, and any trade print at or through a quote fills it. No latency or fees are simulated.
> - The parser assumes a little-endian host (x86) and casts packed structs directly.
> - Single-threaded, single instrument.

## Roadmap

- [x] Zero-copy binary parser
- [x] Order book rebuild from the feed
- [x] Event-driven backtester
- [x] Benchmarks and sanitizer runs
- [ ] Queue-position-aware fill model
- [ ] Order and market-data latency simulation
- [ ] Faster order book (flat arrays / memory pool)
- [ ] Real ITCH-style feed
- [ ] Multi-instrument support

<br/>

<div align="center">

Built by <a href="https://github.com/CoderxRaghav"><b>Raghav Tiwari</b></a>

</div>