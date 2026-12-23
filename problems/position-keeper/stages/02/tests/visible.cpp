#include <string>

#include "position_keeper.h"
#include "test.h"

TEST(UnrealizedProfit) {
    PositionKeeper k;
    k.trade("X", 10, 100);
    k.trade("X", 10, 110);
    CHECK_EQ(k.unrealized("X"), 0);
    k.set_price("X", 120);
    CHECK_EQ(k.unrealized("X"), 300);
    k.trade("X", -15, 120);
    CHECK_EQ(k.realized("X"), 250);
    CHECK_EQ(k.unrealized("X"), 50);
    k.trade("Y", -5, 80);
    k.set_price("Y", 90);
    CHECK_EQ(k.unrealized("Y"), -50);
    CHECK_EQ(k.total(), 250);
}

TEST(ManyPrices) {
    PositionKeeper k;
    for (int i = 0; i < 100'000; ++i) k.trade("X", 1, 100);
    for (int i = 0; i < 5'000; ++i) k.trade("S" + std::to_string(i), 1, 100);
    for (int i = 1; i <= 300'000; ++i) {
        k.set_price("X", i);
        CHECK_EQ(k.total(), 100'000LL * (i - 100));
    }
}
