#include <algorithm>
#include <random>
#include <vector>

#include "order_book.h"
#include "trades.h"

namespace {
// The same rules in the simplest possible way: one list, searched every time.
struct SlowBook {
    std::vector<Order> orders;  // oldest first

    std::vector<Trade> submit(Order in) {
        std::vector<Trade> trades;
        while (in.quantity > 0) {
            auto best = orders.end();
            for (auto it = orders.begin(); it != orders.end(); ++it) {
                if (it->side == in.side) continue;
                const bool ok = in.side == Side::Buy ? it->price <= in.price : it->price >= in.price;
                if (!ok) continue;
                if (best == orders.end() ||
                    (in.side == Side::Buy ? it->price < best->price : it->price > best->price))
                    best = it;
            }
            if (best == orders.end()) break;
            const Quantity q = std::min(in.quantity, best->quantity);
            trades.push_back({best->id, in.id, best->price, q});
            in.quantity -= q;
            best->quantity -= q;
            if (best->quantity == 0) orders.erase(best);
        }
        if (in.quantity > 0) orders.push_back(in);
        return trades;
    }
    bool cancel(OrderId id) {
        return std::erase_if(orders, [id](const Order& o) { return o.id == id; }) > 0;
    }
    Quantity volume_at(Side side, Price price) const {
        Quantity sum = 0;
        for (const Order& o : orders)
            if (o.side == side && o.price == price) sum += o.quantity;
        return sum;
    }
};
}  // namespace

TEST(FilledOrdersAreGone) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 5});
    book.submit({2, Side::Buy, 100, 5});
    CHECK(!book.cancel(1));
    CHECK(!book.cancel(2));
    CHECK_TRADES(book.submit({1, Side::Buy, 90, 1}), {});
    CHECK(book.cancel(1));
}

TEST(SellSideWorksToo) {
    OrderBook book;
    book.submit({1, Side::Buy, 98, 5});
    book.submit({2, Side::Buy, 99, 5});
    CHECK_TRADES(book.submit({3, Side::Sell, 98, 20}), {{2, 3, 99, 5}, {1, 3, 98, 5}});
    CHECK_EQ(book.volume_at(Side::Sell, 98), 10);
}

TEST(SameAsASimpleBookOnRandomOrders) {
    std::mt19937 rng(1);
    OrderBook book;
    SlowBook slow;
    for (OrderId id = 1; id <= 20'000; ++id) {
        if (rng() % 3 == 0) {
            const OrderId old = id - rng() % std::min<OrderId>(id, 60);
            CHECK_EQ(book.cancel(old), slow.cancel(old));
        }
        const Order o{id, rng() % 2 ? Side::Buy : Side::Sell, 100 + static_cast<Price>(rng() % 10),
                      1 + static_cast<Quantity>(rng() % 20)};
        CHECK_EQ(trade_rows(book.submit(o)), trade_rows(slow.submit(o)));
        const Price p = 100 + static_cast<Price>(rng() % 10);
        for (const Side s : {Side::Buy, Side::Sell})
            CHECK_EQ(book.volume_at(s, p), slow.volume_at(s, p));
    }
}
