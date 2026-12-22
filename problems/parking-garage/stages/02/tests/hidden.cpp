#include <memory>

#include "garage.h"
#include "test.h"

namespace {
// A rule that the garage has never heard of.
struct WeekendFlatRate : PricingPolicy {
    Cents fee(Vehicle, Minutes) const override { return 42; }
};
}  // namespace

TEST(FeeDependsOnTheVehicleAndNotOnTheSpot) {
    Garage g({{.large = 1}}, std::make_unique<HourlyPricing>(std::array<Cents, 3>{100, 200, 500}));
    const auto t = g.park("bike", Vehicle::Motorcycle, 0);
    CHECK(t->size == SpotSize::Large);
    CHECK_EQ(g.checkout(t->id, 30), 100);
}

TEST(RulesCanBeCombined) {
    auto price = std::make_unique<HourlyPricing>(std::array<Cents, 3>{100, 200, 500});
    auto cap = std::make_unique<DailyCap>(std::move(price), 1500);
    const GracePeriod p(std::move(cap), 10);
    CHECK_EQ(p.fee(Vehicle::Car, 10), 0);
    CHECK_EQ(p.fee(Vehicle::Car, 48 * 60), 3000);
    CHECK_EQ(p.fee(Vehicle::Car, 48 * 60 + 5), 3200);
}

TEST(CapAboveThePriceChangesNothing) {
    const DailyCap p(std::make_unique<HourlyPricing>(std::array<Cents, 3>{1, 2, 3}), 1000);
    CHECK_EQ(p.fee(Vehicle::Motorcycle, 3 * 24 * 60), 72);
}

TEST(NewRulesNeedNoChangeInGarage) {
    Garage g({{.medium = 1}}, std::make_unique<WeekendFlatRate>());
    const auto t = g.park("A", Vehicle::Car, 5);
    CHECK_EQ(g.checkout(t->id, 5), 42);
    const auto again = g.park("A", Vehicle::Car, 6);
    CHECK(g.leave(again->id));
}
