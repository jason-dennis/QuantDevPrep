#include "order_book.h"
#include "trades.h"

TEST(BestPriceFirst) {
    OrderBook book;
    book.submit({1, Side::Sell, 101, 10});
    book.submit({2, Side::Sell, 100, 5});
    CHECK_TRADES(book.submit({3, Side::Buy, 101, 12}), {{2, 3, 100, 5}, {1, 3, 101, 7}});
    CHECK_EQ(book.volume_at(Side::Sell, 101), 3);
    CHECK(!book.best(Side::Buy).has_value());
}

TEST(OldestOrderFirst) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 5});
    book.submit({2, Side::Buy, 100, 5});
    CHECK_TRADES(book.submit({3, Side::Sell, 100, 7}), {{1, 3, 100, 5}, {2, 3, 100, 2}});
}

TEST(TheRestWaitsInTheBook) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 5});
    CHECK_TRADES(book.submit({2, Side::Buy, 102, 8}), {{1, 2, 100, 5}});
    CHECK_EQ(book.best(Side::Buy), 102);
    CHECK_EQ(book.volume_at(Side::Buy, 102), 3);
    CHECK(!book.best(Side::Sell).has_value());
}

TEST(PartlyFilledOrderKeepsItsPlace) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 10});
    book.submit({2, Side::Sell, 100, 10});
    book.submit({3, Side::Buy, 100, 4});
    CHECK_TRADES(book.submit({4, Side::Buy, 100, 8}), {{1, 4, 100, 6}, {2, 4, 100, 2}});
}

TEST(NoTradeWithoutOverlap) {
    OrderBook book;
    book.submit({1, Side::Sell, 101, 10});
    CHECK_TRADES(book.submit({2, Side::Buy, 100, 10}), {});
}
