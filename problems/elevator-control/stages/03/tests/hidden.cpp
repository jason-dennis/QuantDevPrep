#include "elevator.h"
#include "test.h"

TEST(InvalidCalls) {
    Building b(2, 5);
    CHECK_EQ(b.call(0, Direction::Down), -1);
    CHECK_EQ(b.call(5, Direction::Down), -1);
    CHECK_EQ(b.step().size(), 2u);
    CHECK(b.step()[1].action == Action::Idle);
}

TEST(CallerAheadWhoWantsTheOtherDirection) {
    Building b(2, 30);
    b.select(0, 6);
    b.step();
    b.step();  // car 0 at 2, going up to 6
    // To floor 4, down: car 0 needs (6 - 2) + (6 - 4) = 6, car 1 needs 4.
    CHECK_EQ(b.call(4, Direction::Down), 1);
}

TEST(TurningPointIsAtLeastTheCaller) {
    Building b(2, 30);
    b.select(0, 10);
    for (int i = 0; i < 8; ++i) b.step();  // car 0 at 8, going up to 10
    // To floor 12, down: car 0 needs 12 - 8 = 4, car 1 needs 12.
    CHECK_EQ(b.call(12, Direction::Down), 0);
}

TEST(EarlierCallsMoveTheTurningPoint) {
    Building b(2, 30);
    b.select(0, 5);
    b.step();
    CHECK_EQ(b.call(20, Direction::Down), 0);  // 19 against 20
    // To floor 1, down: car 0 is at 1 but goes to 20 first.
    CHECK_EQ(b.call(1, Direction::Down), 1);
}

TEST(EveryCallIsServed) {
    Building b(3, 12);
    for (int f = 1; f < 11; ++f) {
        b.call(f, Direction::Up);
        b.call(f, Direction::Down);
        b.step();
    }
    bool busy = true;
    int steps = 0;
    while (busy) {
        busy = false;
        for (const Event& ev : b.step()) busy = busy || ev.action != Action::Idle;
        CHECK(++steps < 300);
    }
}
