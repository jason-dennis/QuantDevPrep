#include <stdexcept>

#include "order_book.h"
#include "test.h"

TEST(BestPrices) {
    OrderBook book;
    CHECK(!book.best(Side::Buy).has_value());
    book.submit({1, Side::Buy, 99, 10});
    book.submit({2, Side::Buy, 100, 10});
    book.submit({3, Side::Sell, 103, 10});
    book.submit({4, Side::Sell, 102, 10});
    CHECK_EQ(book.best(Side::Buy), 100);
    CHECK_EQ(book.best(Side::Sell), 102);
}

TEST(VolumeAddsUp) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 10});
    book.submit({2, Side::Buy, 100, 5});
    CHECK_EQ(book.volume_at(Side::Buy, 100), 15);
    CHECK_EQ(book.volume_at(Side::Sell, 100), 0);
    CHECK_EQ(book.volume_at(Side::Buy, 99), 0);
}

TEST(CancelRemovesTheOrder) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 10});
    book.submit({2, Side::Buy, 99, 5});
    CHECK(book.cancel(1));
    CHECK(!book.cancel(1));
    CHECK(!book.cancel(7));
    CHECK_EQ(book.best(Side::Buy), 99);
    CHECK_EQ(book.volume_at(Side::Buy, 100), 0);
}

TEST(BadOrders) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 10});
    int rejected = 0;
    for (const Order& o : {Order{1, Side::Sell, 200, 5}, Order{2, Side::Buy, 100, 0},
                           Order{3, Side::Buy, 100, -4}}) {
        try {
            book.submit(o);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    CHECK_EQ(rejected, 3);
    CHECK_EQ(book.volume_at(Side::Buy, 100), 10);
    CHECK(!book.best(Side::Sell).has_value());
}
