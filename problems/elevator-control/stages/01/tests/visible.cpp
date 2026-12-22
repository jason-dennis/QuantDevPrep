#include <string>

#include "elevator.h"
#include "test.h"

// Runs until the car is idle, for example "m6 o6 m7 o7".
static std::string run(Elevator& e) {
    std::string log;
    for (int i = 0; i < 1000; ++i) {
        const Event ev = e.step();
        if (ev.action == Action::Idle) return log;
        if (!log.empty()) log += ' ';
        log += (ev.action == Action::Open ? 'o' : 'm') + std::to_string(ev.floor);
    }
    return log + " never idle";
}

TEST(TieGoesUp) {
    Elevator e(10, 5);
    CHECK(e.select(7));
    CHECK(e.select(4));
    CHECK(e.select(6));
    CHECK_EQ(run(e), "m6 o6 m7 o7 m6 m5 m4 o4");
    CHECK(e.direction() == Direction::None);
}

TEST(GoesToTheNearestStopFirst) {
    Elevator e(10, 5);
    e.select(9);
    e.select(4);
    CHECK_EQ(run(e), "m4 o4 m5 m6 m7 m8 m9 o9");
}

TEST(NewStopOnTheWay) {
    Elevator e(10);
    e.select(4);
    e.step();
    e.select(2);
    CHECK_EQ(run(e), "m2 o2 m3 m4 o4");
}

TEST(InvalidFloors) {
    Elevator e(3);
    CHECK(!e.select(-1));
    CHECK(!e.select(3));
    CHECK(e.step().action == Action::Idle);
}
