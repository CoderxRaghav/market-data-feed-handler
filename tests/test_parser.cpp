#include <gtest/gtest.h>
#include <vector>
#include <cstring>
#include "feed/parser.hpp"

using namespace feed;

struct Counter {
    int add=0, cancel=0, exec=0, repl=0, trade=0;
    uint64_t last_id = 0;
    void on_add(const AddOrder& m)         { ++add; last_id = m.order_id; }
    void on_cancel(const CancelOrder&)     { ++cancel; }
    void on_execute(const ExecuteOrder&)   { ++exec; }
    void on_replace(const ReplaceOrder&)   { ++repl; }
    void on_trade(const Trade&)            { ++trade; }
};

template <typename T>
void push(std::vector<uint8_t>& buf, const T& m) {
    size_t n = buf.size(); buf.resize(n + sizeof(T));
    std::memcpy(buf.data() + n, &m, sizeof(T));
}

TEST(Parser, ParsesMixedMessages) {
    std::vector<uint8_t> buf;
    push(buf, AddOrder{MsgType::Add, Side::Buy, 1, 99, 10000, 5});
    push(buf, CancelOrder{MsgType::Cancel, 2, 99, 5});
    push(buf, Trade{MsgType::Trade, 3, 10001, 2});
    Counter c;
    auto st = parse(buf.data(), buf.size(), c);
    EXPECT_FALSE(st.error);
    EXPECT_EQ(st.messages, 3u);
    EXPECT_EQ(c.add, 1); EXPECT_EQ(c.cancel, 1); EXPECT_EQ(c.trade, 1);
    EXPECT_EQ(c.last_id, 99u);
}

TEST(Parser, DetectsTruncatedMessage) {
    std::vector<uint8_t> buf;
    push(buf, AddOrder{MsgType::Add, Side::Sell, 1, 1, 10000, 5});
    buf.pop_back();  // last byte kaat do
    Counter c;
    auto st = parse(buf.data(), buf.size(), c);
    EXPECT_TRUE(st.error);
    EXPECT_EQ(st.messages, 0u);
}

TEST(Parser, DetectsUnknownType) {
    std::vector<uint8_t> buf = {'Z', 0, 0, 0};
    Counter c;
    EXPECT_TRUE(parse(buf.data(), buf.size(), c).error);
}