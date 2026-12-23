#include <string>
#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

TEST(ReplaceAZone) {
    FeeCalculator c({100, 1000, 1, 1, 0});
    c.set_zone("DE", {1, 1000, 1, 1, 0});
    c.set_zone("DE", {2, 1000, 1, 1, 0});
    CHECK_EQ(c.fee({"DE", 5, 0}), 2);
    CHECK_EQ(c.fee({"FR", 5, 0}), 100);
}

TEST(NoMinimumAndNoZeros) {
    FeeCalculator c({0, 0, 10, 0, 50});
    CHECK(c.explain({"X", 100, 0, true}).empty());
    CHECK_EQ(c.fee({"X", 100, 0, true}), 0);
    c.set_zone("Y", {50, 100, 10, 0, 1});
    CHECK(c.explain({"Y", 100, 0, true, true, true}) == (Parts{{"base", 50}, {"fragile", 700}}));
    CHECK_EQ(c.fee({"Y", 100, 0, false, false, true}), 45);
}

TEST(TwoCalculators) {
    FeeCalculator a = legacy_calculator();
    const FeeCalculator b = a;
    a.set_zone("RO", {1, 10'000, 1, 1, 0});
    CHECK_EQ(a.fee({"RO", 100, 0}), 1);
    CHECK_EQ(b.fee({"RO", 100, 0}), 1500);
}
