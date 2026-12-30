#include "auction.h"
#include "test.h"

TEST(TheSmallerDifferenceWins) {
    Auction a(10);
    a.add(1, Side::Buy, 20, 10);
    a.add(2, Side::Buy, 10, 5);
    a.add(3, Side::Sell, 10, 10);
    // At 10: 15 and 10. At 20: 10 and 10.
    CHECK((a.indicate() == Result{20, 10}));
}

TEST(ASmallDifferenceIsMoreImportantThanTheReference) {
    Auction a(20);
    a.add(1, Side::Buy, 20, 10);
    a.add(2, Side::Sell, 10, 10);
    a.add(3, Side::Sell, 20, 5);
    // At 10: 10 and 10. At 20: 10 and 15.
    CHECK((a.indicate() == Result{10, 10}));
}

TEST(TheReferenceDecides) {
    Auction high(58), low(41), middle(50);
    for (Auction* a : {&high, &low, &middle}) {
        a->add(1, Side::Buy, 60, 10);
        a->add(2, Side::Sell, 40, 10);
    }
    CHECK((high.indicate() == Result{60, 10}));
    CHECK((low.indicate() == Result{40, 10}));
    CHECK((middle.indicate() == Result{40, 10}));
}

TEST(CancelAndAddAgain) {
    Auction a(100);
    CHECK(a.add(1, Side::Buy, 100, 10));
    CHECK(!a.add(1, Side::Sell, 90, 10));
    CHECK((a.indicate() == Result{0, 0}));
    CHECK(a.add(2, Side::Sell, 100, 4));
    CHECK((a.indicate() == Result{100, 4}));
    CHECK(a.cancel(1));
    CHECK(!a.cancel(1));
    CHECK(!a.cancel(7));
    CHECK((a.indicate() == Result{0, 0}));
    CHECK(a.add(1, Side::Buy, 101, 3));
    CHECK((a.indicate() == Result{100, 3}));
}

TEST(MoreVolumeBeatsEverything) {
    Auction a(100);
    a.add(1, Side::Buy, 100, 10);
    a.add(2, Side::Sell, 100, 10);
    a.add(3, Side::Buy, 200, 100);
    a.add(4, Side::Sell, 200, 11);
    CHECK((a.indicate() == Result{200, 21}));
}
