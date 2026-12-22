#include <memory>

#include "garage.h"
#include "test.h"

static std::unique_ptr<HourlyPricing> hourly() {
    return std::make_unique<HourlyPricing>(std::array<Cents, 3>{100, 200, 500});
}

TEST(EveryStartedHourCounts) {
    const auto p = hourly();
    CHECK_EQ(p->fee(Vehicle::Car, 0), 0);
    CHECK_EQ(p->fee(Vehicle::Car, 1), 200);
    CHECK_EQ(p->fee(Vehicle::Car, 60), 200);
    CHECK_EQ(p->fee(Vehicle::Car, 61), 400);
    CHECK_EQ(p->fee(Vehicle::Truck, 90), 1000);
}

TEST(CheckoutChargesAndFreesTheSpot) {
    Garage g({{.medium = 1}}, hourly());
    const auto t = g.park("A", Vehicle::Car, 600);
    CHECK_EQ(g.checkout(t->id, 725), 600);
    CHECK_EQ(g.free_spots(SpotSize::Medium), 1);
    CHECK(!g.checkout(t->id, 800).has_value());
}

TEST(GracePeriodIsAllOrNothing) {
    const GracePeriod p(hourly(), 15);
    CHECK_EQ(p.fee(Vehicle::Car, 15), 0);
    CHECK_EQ(p.fee(Vehicle::Car, 16), 200);
}

TEST(DailyCapPerStartedDay) {
    const DailyCap p(hourly(), 1500);
    CHECK_EQ(p.fee(Vehicle::Car, 5 * 60), 1000);
    CHECK_EQ(p.fee(Vehicle::Car, 20 * 60), 1500);
    CHECK_EQ(p.fee(Vehicle::Car, 25 * 60), 1700);
}

TEST(NoPolicyMeansFree) {
    Garage g({{.medium = 1}});
    const auto t = g.park("A", Vehicle::Car);
    CHECK_EQ(g.checkout(t->id, 10'000), 0);
}
