#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

TEST(StepsOfTheExample) {
    FeeCalculator c = legacy_calculator();
    c.add_step("tax", [](const Parcel&, const Zone&, long fee) { return fee * 19 / 100; });
    c.add_step("december", [](const Parcel&, const Zone&, long) { return -100L; }, "member");
    CHECK(c.remove_step("fragile"));
    CHECK(!c.remove_step("fragile"));
    const Parcel p{"RO", 100, 0, false, true, true};
    CHECK(c.explain(p) == (Parts{{"base", 1500}, {"december", -100}, {"member", -140}, {"tax", 239}}));
    CHECK_EQ(c.fee(p), 1499);
}
