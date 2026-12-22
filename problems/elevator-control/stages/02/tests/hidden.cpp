#include <random>
#include <string>

#include "elevator.h"
#include "test.h"

namespace {
std::string steps(Elevator& e, int count) {
    std::string log;
    for (int i = 0; i < count; ++i) {
        const Event ev = e.step();
        if (i > 0) log += ' ';
        log += ev.action == Action::Idle ? 'i' : ev.action == Action::Open ? 'o' : 'm';
        log += std::to_string(ev.floor);
    }
    return log;
}
}  // namespace

TEST(BothCallsAtOneFloorBelongToDifferentTrips) {
    Elevator e(10, 3);
    e.select(8);
    e.step();
    e.call(5, Direction::Up);
    e.call(5, Direction::Down);
    CHECK_EQ(steps(e, 10), "m5 o5 m6 m7 m8 o8 m7 m6 m5 o5");
}

TEST(TurningPointFinishesBothCalls) {
    Elevator e(10, 4);
    e.call(5, Direction::Up);
    e.call(5, Direction::Down);
    CHECK_EQ(steps(e, 3), "m5 o5 i5");
}

TEST(TurningPointWithSomethingBehind) {
    Elevator e(10, 4);
    e.select(6);
    e.step();
    e.call(6, Direction::Down);
    e.call(2, Direction::Up);
    CHECK_EQ(steps(e, 7), "m6 o6 m5 m4 m3 m2 o2");
}

TEST(ResultsOfStageOneStillHold) {
    Elevator e(10, 5);
    e.select(7);
    e.select(4);
    e.select(6);
    CHECK_EQ(steps(e, 9), "m6 o6 m7 o7 m6 m5 m4 o4 i4");
}

TEST(NobodyWaitsForever) {
    std::mt19937 rng(11);
    Elevator e(15);
    for (int i = 0; i < 20'000; ++i) {
        const int f = static_cast<int>(rng() % 15);
        const auto kind = rng() % 6;
        if (kind == 0) e.select(f);
        if (kind == 1) e.call(f, Direction::Up);
        if (kind == 2) e.call(f, Direction::Down);
        const Event ev = e.step();
        CHECK(ev.floor >= 0 && ev.floor < 15);
    }
    int left = 0;
    while (e.step().action != Action::Idle) CHECK(++left < 200);
}
