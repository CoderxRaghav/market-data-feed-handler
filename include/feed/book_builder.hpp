#pragma once
#include <cstddef>
#include <cstdint>
#include "feed/messages.hpp"
#include "order_book.hpp"

namespace feed {

class BookBuilder {
public:
    lob::OrderBook book;
    size_t errors = 0;      // unknown id, duplicate id, etc.
    uint64_t last_ts = 0;

    void on_add(const AddOrder& m) {
        last_ts = m.ts;
        lob::Order o{m.order_id, m.side == Side::Buy ? lob::Side::Buy : lob::Side::Sell,
                     m.price, m.qty};
        if (!book.add(o)) ++errors;
    }
    void on_cancel(const CancelOrder& m) {
        last_ts = m.ts;
        if (!book.cancel(m.order_id)) ++errors;
    }
    void on_execute(const ExecuteOrder& m) {
        last_ts = m.ts;
        if (!book.reduce(m.order_id, m.qty)) ++errors;
    }
    void on_replace(const ReplaceOrder& m) {
        last_ts = m.ts;
        auto old = book.find(m.old_id);
        if (!old) { ++errors; return; }
        book.cancel(m.old_id);
        if (!book.add(lob::Order{m.new_id, old->side, m.price, m.qty})) ++errors;
    }
    void on_trade(const Trade& m) { last_ts = m.ts; }
};

}  // namespace feed