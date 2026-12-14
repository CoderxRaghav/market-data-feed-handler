#include <gtest/gtest.h>
#include "bt/backtester.hpp"
using namespace feed;

struct FixedBid {
    void on_book(uint64_t, const lob::OrderBook&, const bt::Portfolio&, bt::Quotes& q) {
        q.bid = {true, 10000, 5};
    }
};

TEST(Backtester, BidFillsOnlyWhenTradeAtOrBelow) {
    bt::Backtester<FixedBid> t{FixedBid{}};
    t.on_add(AddOrder{MsgType::Add, Side::Buy, 1, 1, 9990, 10});
    t.on_trade(Trade{MsgType::Trade, 2, 9999, 3});    // <= 10000: fill 3
    EXPECT_EQ(t.pf.position, 3);
    EXPECT_EQ(t.pf.cash, -30000);
    t.on_trade(Trade{MsgType::Trade, 3, 10001, 2});   // > 10000: no fill
    EXPECT_EQ(t.pf.position, 3);
    EXPECT_EQ(t.pf.fills, 1u);
}