#include <gtest/gtest.h>
#include <cstring>
#include "feed/messages.hpp"

TEST(Messages, AddOrderBytesRoundTrip) {
    feed::AddOrder a{feed::MsgType::Add, feed::Side::Buy, 123, 42, 10050, 7};
    char buf[sizeof(a)];
    std::memcpy(buf, &a, sizeof(a));
    auto* p = reinterpret_cast<const feed::AddOrder*>(buf);
    EXPECT_EQ(p->order_id, 42u);
    EXPECT_EQ(p->price, 10050);
    EXPECT_EQ(static_cast<char>(buf[0]), 'A');
}