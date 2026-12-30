#include <vector>

#include "auction.h"
#include "test.h"

TEST(OnlyMarketOrders) {
    Auction a(70);
    CHECK(a.add_market(1, Side::Buy, 5));
    CHECK((a.indicate() == Result{0, 0}));
    CHECK(a.add_market(2, Side::Sell, 3));
    CHECK(!a.add_market(2, Side::Sell, 3));
    CHECK(!a.add(1, Side::Sell, 3, 3));
    CHECK((a.indicate() == Result{70, 3}));
    CHECK((a.open() == std::vector<Fill>{{1, 3}, {2, 3}}));
    CHECK(a.cancel(1));
    CHECK(!a.cancel(2));
}

TEST(TheyAddNoPrice) {
    Auction a(100);
    a.add_market(1, Side::Buy, 10);
    a.add(2, Side::Sell, 130, 10);
    CHECK((a.indicate() == Result{130, 10}));
    a.add_market(3, Side::Sell, 10);
    // At 130, there are 10 and 20 pieces.
    CHECK((a.open() == std::vector<Fill>{{1, 10}, {3, 10}}));
    CHECK(a.cancel(2));
}

TEST(TheOldestMarketOrderIsFirst) {
    Auction a(100);
    a.add(1, Side::Sell, 1, 5);
    a.add_market(2, Side::Sell, 5);
    a.add_market(3, Side::Sell, 5);
    a.add(4, Side::Buy, 100, 12);
    CHECK((a.open() == std::vector<Fill>{{4, 12}, {2, 5}, {3, 5}, {1, 2}}));
}

TEST(TheLimitInBothDirections) {
    Auction a(200);
    a.set_limit(25);
    a.add(1, Side::Buy, 149, 5);
    a.add(2, Side::Sell, 149, 5);
    CHECK(a.open().empty());
    CHECK(a.cancel(1));
    CHECK(a.cancel(2));
    a.add(1, Side::Buy, 150, 5);
    a.add(2, Side::Sell, 150, 5);
    CHECK_EQ(a.open().size(), 2u);
    // The reference is 150 now, so 188 is too far away.
    a.add(1, Side::Buy, 188, 5);
    a.add(2, Side::Sell, 188, 5);
    CHECK(a.open().empty());
}
