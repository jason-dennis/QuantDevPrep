#include "position_keeper.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    PositionKeeper k;
    k.trade("X", 100, 50);
    k.trade("X", 100, 52);
    k.trade("X", -150, 55);
    CHECK_EQ(k.position("X"), 50);
    CHECK_EQ(k.realized("X"), 650);
    k.trade("X", -80, 51);
    CHECK_EQ(k.position("X"), -30);
    CHECK_EQ(k.realized("X"), 600);
    k.trade("X", 30, 45);
    CHECK_EQ(k.position("X"), 0);
    CHECK_EQ(k.realized("X"), 780);
    CHECK_EQ(k.realized("Y"), 0);
    CHECK_EQ(k.position("Y"), 0);
}
