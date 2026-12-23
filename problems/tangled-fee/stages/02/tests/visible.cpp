#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

TEST(OwnZones) {
    FeeCalculator c({9000, 0, 1000, 500, 100});
    c.set_zone("DE", {2000, 1000, 250, 100, 25});
    CHECK(c.explain({"DE", 1300, 0, true}) == (Parts{{"base", 2000}, {"weight", 200}, {"express", 550}}));
    CHECK_EQ(c.fee({"JP", 1, 0}), 9500);
}

TEST(TheOldPrices) {
    const FeeCalculator c = legacy_calculator();
    for (const char* country : {"RO", "HU", "BG", "FR"})
        for (long grams = 1; grams < 6'000; grams += 7) {
            const Parcel p{country, grams, grams * 31, grams % 2 == 0, grams % 3 == 0, grams % 5 != 0};
            CHECK_EQ(c.fee(p), legacy_fee(p));
        }
}
