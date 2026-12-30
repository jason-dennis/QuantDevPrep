#include <vector>

#include "auction.h"
#include "test.h"

TEST(Example) {
    Auction a(100);
    a.add(1, Side::Buy, 100, 10);
    a.add(2, Side::Buy, 101, 10);
    a.add(3, Side::Sell, 100, 15);
    CHECK((a.open() == std::vector<Fill>{{2, 10}, {1, 5}, {3, 15}}));
    a.add(4, Side::Sell, 90, 9);
    CHECK((a.open() == std::vector<Fill>{{1, 5}, {4, 5}}));
}

TEST(Nothing) {
    Auction a(100);
    CHECK(a.open().empty());
    a.add(1, Side::Buy, 5, 5);
    CHECK(a.open().empty());
    CHECK(a.cancel(1));
}
