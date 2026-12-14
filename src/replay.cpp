#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdio>
#include "feed/parser.hpp"
#include "feed/book_builder.hpp"

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "feed.bin";
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }
    struct stat sb; fstat(fd, &sb);
    void* p = mmap(nullptr, sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }

    feed::BookBuilder b;
    auto st = feed::parse(static_cast<const uint8_t*>(p), sb.st_size, b);
    auto bid = b.book.best_bid(), ask = b.book.best_ask();
    std::printf("messages=%zu parse_error=%d book_errors=%zu live_orders=%zu\n",
                st.messages, st.error, b.errors, b.book.order_count());
    std::printf("best_bid=%lld best_ask=%lld\n",
                bid ? (long long)*bid : -1LL, ask ? (long long)*ask : -1LL);
}