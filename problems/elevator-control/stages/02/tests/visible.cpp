#include <string>

#include "elevator.h"
#include "test.h"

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

TEST(PicksUpOnTheWayAndTurnsAtTheTop) {
    Elevator e(10);
    CHECK(e.call(5, Direction::Down));
    CHECK(e.call(3, Direction::Up));
    CHECK_EQ(run(e), "m1 m2 m3 o3 m4 m5 o5");
}

TEST(PassesPeopleWhoWantTheOtherDirection) {
    Elevator e(10, 4);
    e.select(8);
    e.step();
    e.call(6, Direction::Down);
    CHECK_EQ(run(e), "m6 m7 m8 o8 m7 m6 o6");
}

TEST(CallsThatMakeNoSense) {
    Elevator e(4);
    CHECK(!e.call(0, Direction::Down));
    CHECK(!e.call(3, Direction::Up));
    CHECK(!e.call(4, Direction::Down));
    CHECK(!e.call(1, Direction::None));
    CHECK(e.step().action == Action::Idle);
}
