#include <vector>

#include "auction.h"
#include "test.h"

TEST(Example) {
    Auction a(100);
    a.add(1, Side::Buy, 120, 10);
    CHECK(a.add_market(2, Side::Buy, 5));
    a.add(3, Side::Sell, 120, 8);
    a.set_limit(10);
    CHECK((a.indicate() == Result{120, 8}));
    CHECK(a.open().empty());
    a.set_limit(20);
    CHECK((a.open() == std::vector<Fill>{{2, 5}, {1, 3}, {3, 8}}));
}
