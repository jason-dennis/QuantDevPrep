#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

TEST(TheSumIsTheOldFee) {
    for (const char* country : {"RO", "HU", "BG", "FR", "", "ro"})
        for (const long grams : {1, 499, 500, 501, 999, 1000, 1001, 1500, 1999, 2000, 2001, 2500, 3000, 3001, 31337})
            for (const long value : {0, 199, 99'999, 100'000, 100'001, 100'199, 7'654'321})
                for (int flags = 0; flags < 8; ++flags) {
                    const Parcel p{country, grams, value, (flags & 1) != 0, (flags & 2) != 0, (flags & 4) != 0};
                    long sum = 0;
                    for (const Part& part : explain_fee(p)) {
                        CHECK(part.amount != 0);
                        CHECK((part.amount < 0) == (part.name == "member"));
                        sum += part.amount;
                    }
                    CHECK_EQ(sum, legacy_fee(p));
                }
}

TEST(AllParts) {
    CHECK(explain_fee({"BG", 2001, 100'000, false, true, true}) ==
          (Parts{{"base", 2500}, {"weight", 300}, {"fragile", 700}, {"member", -350}}));
    CHECK(explain_fee({"BG", 2001, 100'001, true, true, true}) ==
          (Parts{{"base", 2500}, {"weight", 300}, {"express", 2800}, {"insurance", 500}}));
    CHECK(explain_fee({"US", 501, 1, true, false, false}) ==
          (Parts{{"base", 6000}, {"weight", 800}, {"express", 6800}}));
}
