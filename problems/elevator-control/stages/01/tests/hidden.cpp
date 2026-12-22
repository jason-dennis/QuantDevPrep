#include <random>
#include <set>

#include "elevator.h"
#include "test.h"

TEST(StopAtTheCurrentFloorOpensAtOnce) {
    Elevator e(5, 2);
    e.select(2);
    const Event ev = e.step();
    CHECK(ev.action == Action::Open);
    CHECK_EQ(ev.floor, 2);
    CHECK(e.step().action == Action::Idle);
}

TEST(StopBehindWaitsUntilTheCarTurns) {
    Elevator e(10, 3);
    e.select(6);
    e.step();
    e.step();  // at 5, going up
    e.select(4);
    CHECK(e.direction() == Direction::Up);
    CHECK_EQ(e.step().floor, 6);
    CHECK(e.step().action == Action::Open);
    CHECK_EQ(e.step().floor, 5);
    CHECK(e.direction() == Direction::Down);
}

TEST(EveryStopIsServedOnceWithoutDetours) {
    std::mt19937 rng(3);
    for (int round = 0; round < 200; ++round) {
        Elevator e(20, static_cast<int>(rng() % 20));
        std::set<int> stops;
        for (int i = 0; i < 6; ++i) stops.insert(static_cast<int>(rng() % 20));
        for (const int s : stops) e.select(s);
        int turns = 0;
        Direction last = Direction::None;
        for (Event ev = e.step(); ev.action != Action::Idle; ev = e.step()) {
            if (ev.action == Action::Open) CHECK_EQ(stops.erase(ev.floor), 1u);
            if (last != Direction::None && e.direction() != Direction::None && e.direction() != last)
                ++turns;
            last = e.direction();
        }
        CHECK(stops.empty());
        CHECK(turns <= 1);
    }
}
