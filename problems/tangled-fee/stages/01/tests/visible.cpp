#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

TEST(ExampleFromTheDescription) {
    CHECK(explain_fee({"RO", 3500, 5000, true, true, true}) ==
          (Parts{{"base", 1500}, {"weight", 400}, {"express", 950}, {"fragile", 700}}));
    CHECK(explain_fee({"FR", 400, 200000, false, true, true}) ==
          (Parts{{"base", 6000}, {"insurance", 1000}, {"member", -700}}));
    CHECK(explain_fee({"HU", 2000, 0}) == (Parts{{"base", 2500}}));
}
