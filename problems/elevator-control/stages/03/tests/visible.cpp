#include "elevator.h"
#include "test.h"

TEST(IdleCarsUseTheDistance) {
    Building b(2, 10);
    CHECK(b.select(1, 6));
    for (int i = 0; i < 8; ++i) b.step();
    CHECK_EQ(b.car(1).floor(), 6);
    CHECK_EQ(b.call(5, Direction::Down), 1);
    CHECK_EQ(b.call(2, Direction::Up), 0);
}

TEST(TieTakesTheFirstCar) {
    Building b(3, 10);
    CHECK_EQ(b.call(4, Direction::Up), 0);
}

TEST(CarMovingAwayIsFar) {
    Building b(2, 20);
    b.select(0, 15);
    for (int i = 0; i < 6; ++i) b.step();  // car 0 at 6, going up to 15
    // car 0: (15 - 6) + (15 - 5) = 19, car 1: 5
    CHECK_EQ(b.call(5, Direction::Up), 1);
    CHECK_EQ(b.call(8, Direction::Up), 0);
}
