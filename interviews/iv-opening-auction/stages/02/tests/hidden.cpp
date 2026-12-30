#include <vector>

#include "auction.h"
#include "test.h"

TEST(TheOlderOrderIsFirst) {
    Auction a(50);
    a.add(5, Side::Sell, 50, 4);
    a.add(3, Side::Sell, 50, 4);
    a.add(9, Side::Sell, 49, 4);
    a.add(1, Side::Buy, 50, 10);
    CHECK((a.open() == std::vector<Fill>{{1, 10}, {9, 4}, {5, 4}, {3, 2}}));
}

TEST(TheRestKeepsItsPlace) {
    Auction a(50);
    a.add(1, Side::Buy, 50, 10);
    a.add(2, Side::Buy, 50, 10);
    a.add(3, Side::Sell, 50, 5);
    CHECK((a.open() == std::vector<Fill>{{1, 5}, {3, 5}}));
    a.add(4, Side::Sell, 50, 7);
    CHECK((a.open() == std::vector<Fill>{{1, 5}, {2, 2}, {4, 7}}));
    CHECK(!a.cancel(1));
    CHECK(a.add(1, Side::Buy, 50, 1));
    CHECK(a.cancel(2));
    CHECK(!a.add(1, Side::Buy, 50, 1));
}

TEST(TheReferenceMoves) {
    Auction a(100);
    a.add(1, Side::Buy, 40, 5);
    a.add(2, Side::Sell, 40, 5);
    CHECK_EQ(a.open().size(), 2u);
    a.add(3, Side::Buy, 100, 5);
    a.add(4, Side::Sell, 30, 5);
    // 30 is nearer to 40 than 100 is.
    CHECK((a.indicate() == Result{30, 5}));
}

TEST(AnEmptyAuctionChangesNoReference) {
    Auction a(100);
    CHECK(a.open().empty());
    a.add(1, Side::Buy, 110, 5);
    a.add(2, Side::Sell, 60, 5);
    CHECK((a.indicate() == Result{110, 5}));
}
