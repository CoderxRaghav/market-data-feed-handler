#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <chrono>
#include <cstdio>
#include "feed/parser.hpp"
#include "bt/backtester.hpp"

// Best bid/ask pe quote karo, inventory limit ke saath
struct MakerStrategy {
    int64_t max_pos = 100;
    uint32_t clip = 10;
    void on_book(uint64_t, const lob::OrderBook& book, const bt::Portfolio& pf, bt::Quotes& q) {
        auto b = book.best_bid(), a = book.best_ask();
        q.bid = {}; q.ask = {};
        if (!b || !a) return;
        if (pf.position < max_pos)  q.bid = {true, *b, clip};
        if (pf.position > -max_pos) q.ask = {true, *a, clip};
    }
};

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "feed.bin";
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }
    struct stat sb; fstat(fd, &sb);
    void* p = mmap(nullptr, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }

    bt::Backtester<MakerStrategy> bt{MakerStrategy{}};
    auto t0 = std::chrono::steady_clock::now();
    auto st = feed::parse(static_cast<const uint8_t*>(p), sb.st_size, bt);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    std::printf("messages=%zu time=%.2fs (%.2fM msgs/s)\n", st.messages, secs, st.messages / secs / 1e6);
    std::printf("fills=%zu position=%lld cash=%lld mid=%.1f pnl=%.1f ticks\n",
                bt.pf.fills, (long long)bt.pf.position, (long long)bt.pf.cash, bt.last_mid, bt.pnl());
}