#include "order_book.h"
#include "trades.h"

TEST(SlicesGoToTheEndOfTheQueue) {
    OrderBook book;
    CHECK_TRADES(book.submit_iceberg({1, Side::Sell, 100, 25}, 10), {});
    book.submit({2, Side::Sell, 100, 5});
    CHECK_EQ(book.volume_at(Side::Sell, 100), 15);
    CHECK_TRADES(book.submit({3, Side::Buy, 100, 18}),
                 {{1, 3, 100, 10}, {2, 3, 100, 5}, {1, 3, 100, 3}});
    CHECK_EQ(book.volume_at(Side::Sell, 100), 7);
}

TEST(OneOrderCanEatSeveralSlices) {
    OrderBook book;
    book.submit_iceberg({1, Side::Buy, 50, 7}, 3);
    CHECK_TRADES(book.submit({2, Side::Sell, 50, 10}), {{1, 2, 50, 3}, {1, 2, 50, 3}, {1, 2, 50, 1}});
    CHECK_EQ(book.volume_at(Side::Sell, 50), 3);
}

TEST(CancelRemovesTheHiddenPartToo) {
    OrderBook book;
    book.submit_iceberg({1, Side::Sell, 100, 25}, 10);
    CHECK(book.cancel(1));
    CHECK(!book.best(Side::Sell).has_value());
    CHECK_TRADES(book.submit({2, Side::Buy, 100, 5}), {});
}

TEST(FokSeesHiddenQuantity) {
    OrderBook book;
    book.submit_iceberg({1, Side::Sell, 100, 25}, 10);
    CHECK_TRADES(book.submit({2, Side::Buy, 100, 26}, TimeInForce::FOK), {});
    CHECK_TRADES(book.submit({3, Side::Buy, 100, 25}, TimeInForce::FOK),
                 {{1, 3, 100, 10}, {1, 3, 100, 10}, {1, 3, 100, 5}});
}
