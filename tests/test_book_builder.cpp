#include <gtest/gtest.h>
#include "feed/book_builder.hpp"
using namespace feed;

TEST(BookBuilder, AddExecuteReplaceCancel) {
    BookBuilder b;
    b.on_add(AddOrder{MsgType::Add, Side::Buy, 1, 1, 10000, 10});
    b.on_add(AddOrder{MsgType::Add, Side::Sell, 2, 2, 10005, 20});
    EXPECT_EQ(b.book.best_bid(), 10000);
    EXPECT_EQ(b.book.best_ask(), 10005);

    b.on_execute(ExecuteOrder{MsgType::Execute, 3, 1, 4});
    EXPECT_EQ(b.book.volume_at(lob::Side::Buy, 10000), 6u);

    b.on_replace(ReplaceOrder{MsgType::Replace, 4, 2, 3, 10003, 15});
    EXPECT_EQ(b.book.best_ask(), 10003);
    EXPECT_EQ(b.book.volume_at(lob::Side::Sell, 10005), 0u);

    b.on_cancel(CancelOrder{MsgType::Cancel, 5, 1, 6});
    EXPECT_FALSE(b.book.best_bid().has_value());
    EXPECT_EQ(b.errors, 0u);
}