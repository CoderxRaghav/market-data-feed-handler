#pragma once
#include <algorithm>
#include <cstdint>
#include <utility>
#include "feed/messages.hpp"
#include "feed/book_builder.hpp"

namespace bt {

struct Quote  { bool active = false; int64_t price = 0; uint32_t qty = 0; };
struct Quotes { Quote bid, ask; };

struct Portfolio {
    int64_t position = 0;
    int64_t cash = 0;       // ticks * qty
    size_t  fills = 0;
};

// Strategy needs: void on_book(uint64_t ts, const lob::OrderBook&, const Portfolio&, Quotes&)
template <typename Strategy>
class Backtester {
public:
    explicit Backtester(Strategy s) : strat_(std::move(s)) {}

    feed::BookBuilder builder;
    Portfolio pf;
    Quotes quotes;
    double last_mid = 0;

    void on_add(const feed::AddOrder& m)         { builder.on_add(m);     step(m.ts); }
    void on_cancel(const feed::CancelOrder& m)   { builder.on_cancel(m);  step(m.ts); }
    void on_execute(const feed::ExecuteOrder& m) { builder.on_execute(m); step(m.ts); }
    void on_replace(const feed::ReplaceOrder& m) { builder.on_replace(m); step(m.ts); }
    void on_trade(const feed::Trade& m) {
        builder.on_trade(m);
        fill(m.price, m.qty);
        step(m.ts);
    }

    double pnl() const { return pf.cash + pf.position * last_mid; }

private:
    void step(uint64_t ts) {
        auto b = builder.book.best_bid(), a = builder.book.best_ask();
        if (b && a) last_mid = (*b + *a) / 2.0;
        strat_.on_book(ts, builder.book, pf, quotes);
    }

    void fill(int64_t price, uint32_t qty) {
        if (quotes.bid.active && price <= quotes.bid.price) {
            uint32_t f = std::min(qty, quotes.bid.qty);
            pf.position += f; pf.cash -= static_cast<int64_t>(f) * quotes.bid.price;
            quotes.bid.qty -= f; ++pf.fills;
            if (quotes.bid.qty == 0) quotes.bid.active = false;
        }
        if (quotes.ask.active && price >= quotes.ask.price) {
            uint32_t f = std::min(qty, quotes.ask.qty);
            pf.position -= f; pf.cash += static_cast<int64_t>(f) * quotes.ask.price;
            quotes.ask.qty -= f; ++pf.fills;
            if (quotes.ask.qty == 0) quotes.ask.active = false;
        }
    }

    Strategy strat_;
};

}  // namespace bt