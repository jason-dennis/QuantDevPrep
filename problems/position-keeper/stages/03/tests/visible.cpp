#include "position_keeper.h"
#include "test.h"

TEST(BustTheExample) {
    PositionKeeper k;
    CHECK_EQ(k.trade("X", 10, 100), 0u);
    CHECK_EQ(k.trade("X", 10, 200), 1u);
    CHECK_EQ(k.trade("X", -10, 210), 2u);
    CHECK_EQ(k.realized("X"), 1'100);
    CHECK(k.bust(0));
    CHECK_EQ(k.realized("X"), 100);
    CHECK_EQ(k.position("X"), 0);
    CHECK(!k.bust(0));
    CHECK(!k.bust(3));
    CHECK_EQ(k.total(), 100);
}
