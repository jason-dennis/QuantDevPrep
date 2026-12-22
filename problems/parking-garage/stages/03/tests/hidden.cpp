#include <vector>

#include "garage.h"
#include "test.h"

TEST(ReportsTheSpotSizeAndNotTheVehicle) {
    Garage g({{.small = 0, .medium = 0, .large = 1}});
    std::vector<SpotSize> sizes;
    g.on_availability([&](SpotSize s, bool) { sizes.push_back(s); });
    g.park("bike", Vehicle::Motorcycle);
    CHECK_EQ(sizes.size(), 1u);
    CHECK(sizes[0] == SpotSize::Large);
}

TEST(SeveralListenersInOrder) {
    Garage g({{.medium = 1}});
    std::vector<int> order;
    g.on_availability([&](SpotSize, bool) { order.push_back(1); });
    g.on_availability([&](SpotSize, bool) { order.push_back(2); });
    const auto t = g.park("A", Vehicle::Car);
    g.checkout(t->id, 10);
    CHECK_EQ(order, (std::vector<int>{1, 2, 1, 2}));
}

TEST(FailedOperationsAreSilent) {
    Garage g({{.medium = 1}});
    g.park("A", Vehicle::Car);
    int calls = 0;
    g.on_availability([&](SpotSize, bool) { ++calls; });
    g.park("B", Vehicle::Car);
    g.park("A", Vehicle::Car);
    g.leave(99);
    CHECK_EQ(calls, 0);
}

TEST(SpotIsAlreadyUsableInsideTheListener) {
    Garage g({{.medium = 1}});
    const auto t = g.park("A", Vehicle::Car);
    bool parked = false;
    g.on_availability([&](SpotSize, bool available) {
        if (available && !parked) parked = g.park("A", Vehicle::Car).has_value();
    });
    g.leave(t->id);
    CHECK(parked);
    CHECK_EQ(g.free_spots(SpotSize::Medium), 0);
}
