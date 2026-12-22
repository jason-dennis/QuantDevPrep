#include "garage.h"
#include "test.h"

TEST(UsesTheSmallestSpotThatFits) {
    Garage g({{.small = 1, .medium = 1, .large = 0}, {.small = 0, .medium = 0, .large = 1}});
    CHECK(g.park("CJ-01", Vehicle::Motorcycle)->size == SpotSize::Small);
    CHECK(g.park("CJ-02", Vehicle::Motorcycle)->size == SpotSize::Medium);
    const auto car = g.park("CJ-03", Vehicle::Car);
    CHECK(car.has_value());
    CHECK(car->size == SpotSize::Large);
    CHECK_EQ(car->level, 1);
    CHECK(!g.park("CJ-04", Vehicle::Car).has_value());
}

TEST(LowestLevelThenLowestNumber) {
    Garage g({{.medium = 2}, {.medium = 1}});
    CHECK_EQ(g.park("A", Vehicle::Car)->number, 0);
    CHECK_EQ(g.park("B", Vehicle::Car)->number, 1);
    CHECK_EQ(g.park("C", Vehicle::Car)->level, 1);
}

TEST(LeavingFreesTheSpot) {
    Garage g({{.large = 1}});
    const auto t = g.park("A", Vehicle::Truck);
    CHECK_EQ(t->id, 1u);
    CHECK_EQ(g.free_spots(SpotSize::Large), 0);
    CHECK(g.leave(t->id));
    CHECK_EQ(g.free_spots(SpotSize::Large), 1);
    CHECK(!g.leave(t->id));
    CHECK_EQ(g.park("B", Vehicle::Truck)->id, 2u);
}

TEST(SamePlateOnlyOnce) {
    Garage g({{.medium = 5}});
    const auto t = g.park("A", Vehicle::Car);
    CHECK(!g.park("A", Vehicle::Car).has_value());
    CHECK_EQ(g.free_spots(SpotSize::Medium), 4);
    g.leave(t->id);
    CHECK(g.park("A", Vehicle::Car).has_value());
}
