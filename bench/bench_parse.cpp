#include <benchmark/benchmark.h>
#include <cstdint>
#include <fstream>
#include <memory>
#include <vector>
#include "feed/parser.hpp"
#include "feed/book_builder.hpp"

static std::vector<uint8_t> load(const char* path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    std::vector<uint8_t> v(static_cast<size_t>(f.tellg()));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(v.data()), v.size());
    return v;
}
static const std::vector<uint8_t> data = load("feed.bin");

// Checksum sink: compiler parse loop ko optimize-away na kar de
struct Sink {
    uint64_t sum = 0;
    void on_add(const feed::AddOrder& m)       { sum += m.order_id + m.qty; }
    void on_cancel(const feed::CancelOrder& m) { sum += m.order_id; }
    void on_execute(const feed::ExecuteOrder& m){ sum += m.qty; }
    void on_replace(const feed::ReplaceOrder& m){ sum += m.new_id; }
    void on_trade(const feed::Trade& m)        { sum += m.price; }
};

static void BM_ParseOnly(benchmark::State& state) {
    if (data.empty()) { state.SkipWithError("feed.bin missing (run from project root)"); return; }
    size_t msgs = 0;
    for (auto _ : state) {
        Sink s;
        msgs = feed::parse(data.data(), data.size(), s).messages;
        benchmark::DoNotOptimize(s.sum);
    }
    state.SetItemsProcessed(state.iterations() * msgs);
    state.SetBytesProcessed(state.iterations() * data.size());
}
BENCHMARK(BM_ParseOnly)->Unit(benchmark::kMillisecond);

static void BM_ParseAndBuildBook(benchmark::State& state) {
    if (data.empty()) { state.SkipWithError("feed.bin missing (run from project root)"); return; }
    size_t msgs = 0;
    for (auto _ : state) {
        auto b = std::make_unique<feed::BookBuilder>();
        msgs = feed::parse(data.data(), data.size(), *b).messages;
        benchmark::DoNotOptimize(b->errors);
        state.PauseTiming();
        b.reset();                 // book free karne ka time na gino
        state.ResumeTiming();
    }
    state.SetItemsProcessed(state.iterations() * msgs);
}
BENCHMARK(BM_ParseAndBuildBook)->Unit(benchmark::kMillisecond);