#include <string>

#include "garage.h"
#include "test.h"

TEST(TrucksNeverTakeSmallerSpots) {
    Garage g({{.small = 3, .medium = 3, .large = 0}});
    CHECK(!g.park("T", Vehicle::Truck).has_value());
    CHECK(g.park("T", Vehicle::Car).has_value());  // the failed attempt left no trace
}

TEST(SmallestSizeBeatsLowestLevel) {
    Garage g({{.large = 5}, {.medium = 1}});
    const auto t = g.park("A", Vehicle::Car);
    CHECK_EQ(t->level, 1);
    CHECK(t->size == SpotSize::Medium);
}

TEST(FreedSpotWithTheLowestNumberComesFirst) {
    Garage g({{.medium = 4}});
    for (const char* plate : {"A", "B", "C", "D"}) g.park(plate, Vehicle::Car);
    g.leave(3);
    g.leave(2);
    CHECK_EQ(g.park("E", Vehicle::Car)->number, 1);
    CHECK_EQ(g.park("F", Vehicle::Car)->number, 2);
}

TEST(EmptyGarage) {
    Garage g({});
    CHECK(!g.park("A", Vehicle::Motorcycle).has_value());
    CHECK_EQ(g.free_spots(SpotSize::Small), 0);
    CHECK(!g.leave(0));
}

TEST(BigGarageStaysFast) {
    Garage g({{.medium = 50'000}, {.medium = 50'000}});
    for (int i = 0; i < 100'000; ++i) CHECK(g.park(std::to_string(i), Vehicle::Car).has_value());
    CHECK(!g.park("full", Vehicle::Car).has_value());
    for (std::uint64_t id = 1; id <= 100'000; ++id) CHECK(g.leave(id));
    CHECK_EQ(g.free_spots(SpotSize::Medium), 100'000);
}
