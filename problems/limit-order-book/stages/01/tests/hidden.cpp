#include "order_book.h"
#include "test.h"

TEST(IdCanBeUsedAgainAfterCancel) {
    OrderBook book;
    book.submit({1, Side::Buy, 100, 10});
    book.cancel(1);
    book.submit({1, Side::Sell, 105, 3});
    CHECK(!book.best(Side::Buy).has_value());
    CHECK_EQ(book.volume_at(Side::Sell, 105), 3);
}

TEST(CancelInTheMiddleOfALevel) {
    OrderBook book;
    for (OrderId id = 1; id <= 5; ++id) book.submit({id, Side::Sell, 50, static_cast<Quantity>(id)});
    CHECK(book.cancel(3));
    CHECK_EQ(book.volume_at(Side::Sell, 50), 12);
    for (const OrderId id : {1, 5, 2}) CHECK(book.cancel(id));
    CHECK_EQ(book.best(Side::Sell), 50);
    CHECK(book.cancel(4));
    CHECK(!book.best(Side::Sell).has_value());
}

TEST(NegativePricesAreFine) {
    OrderBook book;  // spreads and even oil have traded below zero
    book.submit({1, Side::Buy, -5, 1});
    book.submit({2, Side::Buy, -3, 1});
    CHECK_EQ(book.best(Side::Buy), -3);
}

TEST(CancelDoesNotSearchTheLevel) {
    OrderBook book;
    constexpr OrderId kOrders = 200'000;
    for (OrderId id = 1; id <= kOrders; ++id) book.submit({id, Side::Buy, 100, 1});
    for (OrderId id = kOrders; id >= 1; --id) CHECK(book.cancel(id));
    CHECK(!book.best(Side::Buy).has_value());
}
