#include "auction.h"
#include "test.h"

TEST(Example) {
    Auction a(100);
    CHECK(a.add(1, Side::Buy, 102, 10));
    CHECK(a.add(2, Side::Buy, 100, 20));
    CHECK(a.add(3, Side::Sell, 99, 15));
    CHECK(a.add(4, Side::Sell, 101, 10));
    CHECK((a.indicate() == Result{100, 15}));
}

TEST(NothingToTrade) {
    Auction a(100);
    CHECK((a.indicate() == Result{0, 0}));
    a.add(1, Side::Buy, 90, 10);
    a.add(2, Side::Sell, 95, 10);
    CHECK((a.indicate() == Result{0, 0}));
}
