#include "order_book.h"
#include "trades.h"

TEST(IocDropsTheRest) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 5});
    CHECK_TRADES(book.submit({2, Side::Buy, 100, 8}, TimeInForce::IOC), {{1, 2, 100, 5}});
    CHECK(!book.best(Side::Buy).has_value());
    CHECK(!book.cancel(2));
}

TEST(FokIsAllOrNothing) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 5});
    book.submit({2, Side::Sell, 101, 5});
    CHECK_TRADES(book.submit({3, Side::Buy, 101, 11}, TimeInForce::FOK), {});
    CHECK_TRADES(book.submit({4, Side::Buy, 100, 6}, TimeInForce::FOK), {});
    CHECK_EQ(book.volume_at(Side::Sell, 100), 5);
    CHECK_TRADES(book.submit({5, Side::Buy, 101, 10}, TimeInForce::FOK),
                 {{1, 5, 100, 5}, {2, 5, 101, 5}});
}

TEST(DayIsTheDefault) {
    OrderBook book;
    book.submit({1, Side::Sell, 100, 5});
    book.submit({2, Side::Buy, 100, 8});
    CHECK_EQ(book.volume_at(Side::Buy, 100), 3);
}
