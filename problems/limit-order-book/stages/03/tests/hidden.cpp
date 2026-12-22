#include <stdexcept>

#include "order_book.h"
#include "trades.h"

TEST(SellSide) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 5});
    book.submit({2, Side::Buy, 99, 5});
    CHECK_TRADES(book.submit({3, Side::Sell, 100, 6}, TimeInForce::FOK), {});
    CHECK_TRADES(book.submit({4, Side::Sell, 99, 6}, TimeInForce::FOK),
                 {{1, 4, 100, 5}, {2, 4, 99, 1}});
    CHECK_TRADES(book.submit({5, Side::Sell, 99, 9}, TimeInForce::IOC), {{2, 5, 99, 4}});
    CHECK(!book.best(Side::Buy).has_value());
    CHECK(!book.best(Side::Sell).has_value());
}

TEST(EmptyBook) {
    OrderBook book;
    CHECK_TRADES(book.submit({1, Side::Buy, 100, 1}, TimeInForce::FOK), {});
    CHECK_TRADES(book.submit({1, Side::Buy, 100, 1}, TimeInForce::IOC), {});
    CHECK_TRADES(book.submit({1, Side::Buy, 100, 1}), {});
    CHECK(book.cancel(1));
}

TEST(ChecksComeFirst) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 1});
    int rejected = 0;
    for (const Order& o : {Order{1, Side::Sell, 100, 1}, Order{2, Side::Sell, 100, 0}}) {
        try {
            book.submit(o, TimeInForce::FOK);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    CHECK_EQ(rejected, 2);
    CHECK_EQ(book.volume_at(Side::Buy, 100), 1);
}
