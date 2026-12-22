#include <algorithm>
#include <random>
#include <stdexcept>
#include <vector>

#include "order_book.h"
#include "trades.h"

namespace {
struct SlowBook {
    struct Entry {
        Order order;  // quantity is the visible part
        Quantity hidden;
        Quantity display;
    };
    std::vector<Entry> entries;  // oldest first

    std::vector<Trade> submit(Order in, Quantity display) {
        std::vector<Trade> trades;
        while (in.quantity > 0) {
            auto best = entries.end();
            for (auto it = entries.begin(); it != entries.end(); ++it) {
                const Order& o = it->order;
                if (o.side == in.side) continue;
                if (in.side == Side::Buy ? o.price > in.price : o.price < in.price) continue;
                if (best == entries.end() || (in.side == Side::Buy ? o.price < best->order.price
                                                                   : o.price > best->order.price))
                    best = it;
            }
            if (best == entries.end()) break;
            const Quantity q = std::min(in.quantity, best->order.quantity);
            trades.push_back({best->order.id, in.id, best->order.price, q});
            in.quantity -= q;
            best->order.quantity -= q;
            if (best->order.quantity > 0) continue;
            Entry next = *best;
            entries.erase(best);
            if (next.hidden == 0) continue;
            next.order.quantity = std::min(next.hidden, next.display);
            next.hidden -= next.order.quantity;
            entries.push_back(next);
        }
        if (in.quantity > 0) {
            const Quantity rest = in.quantity;
            in.quantity = std::min(rest, display);
            entries.push_back({in, rest - in.quantity, display});
        }
        return trades;
    }
    bool cancel(OrderId id) {
        return std::erase_if(entries, [id](const Entry& e) { return e.order.id == id; }) > 0;
    }
    Quantity volume_at(Side side, Price price) const {
        Quantity sum = 0;
        for (const Entry& e : entries)
            if (e.order.side == side && e.order.price == price) sum += e.order.quantity;
        return sum;
    }
};
}  // namespace

TEST(ArrivesWithItsFullQuantity) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 30});
    CHECK_TRADES(book.submit_iceberg({2, Side::Buy, 101, 50}, 5), {{1, 2, 100, 30}});
    CHECK_EQ(book.volume_at(Side::Buy, 101), 5);
}

TEST(PartlyFilledSliceKeepsItsPlace) {
    OrderBook book;
    book.submit_iceberg({1, Side::Sell, 100, 20}, 10);
    book.submit({2, Side::Sell, 100, 10});
    book.submit({3, Side::Buy, 100, 4});
    CHECK_TRADES(book.submit({4, Side::Buy, 100, 7}), {{1, 4, 100, 6}, {2, 4, 100, 1}});
}

TEST(BadDisplay) {
    OrderBook book;
    int rejected = 0;
    for (const Quantity display : {0, -1}) {
        try {
            book.submit_iceberg({1, Side::Sell, 100, 20}, display);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    CHECK_EQ(rejected, 2);
    book.submit_iceberg({1, Side::Sell, 100, 20}, 1000);
    CHECK_EQ(book.volume_at(Side::Sell, 100), 20);
}

TEST(SameAsASimpleBookOnRandomOrders) {
    std::mt19937 rng(2);
    OrderBook book;
    SlowBook slow;
    for (OrderId id = 1; id <= 20'000; ++id) {
        if (rng() % 3 == 0) {
            const OrderId old = id - rng() % std::min<OrderId>(id, 60);
            CHECK_EQ(book.cancel(old), slow.cancel(old));
        }
        const Order o{id, rng() % 2 ? Side::Buy : Side::Sell, 100 + static_cast<Price>(rng() % 8),
                      1 + static_cast<Quantity>(rng() % 30)};
        if (rng() % 3 == 0) {
            const Quantity display = 1 + static_cast<Quantity>(rng() % 10);
            CHECK_EQ(trade_rows(book.submit_iceberg(o, display)), trade_rows(slow.submit(o, display)));
        } else {
            CHECK_EQ(trade_rows(book.submit(o)), trade_rows(slow.submit(o, o.quantity)));
        }
        const Price p = 100 + static_cast<Price>(rng() % 8);
        for (const Side s : {Side::Buy, Side::Sell})
            CHECK_EQ(book.volume_at(s, p), slow.volume_at(s, p));
    }
}
