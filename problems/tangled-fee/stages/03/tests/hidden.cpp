#include <stdexcept>
#include <string>
#include <vector>

#include "shipping_fee.h"
#include "test.h"

using Parts = std::vector<Part>;

namespace {
bool is_refused(FeeCalculator& c, const std::string& name, const std::string& before = "") {
    try {
        c.add_step(name, [](const Parcel&, const Zone&, long) { return 1L; }, before);
        return false;
    } catch (const std::invalid_argument&) {
        return true;
    }
}
}  // namespace

TEST(WrongNames) {
    FeeCalculator c = legacy_calculator();
    CHECK(is_refused(c, "base"));
    CHECK(is_refused(c, ""));
    CHECK(is_refused(c, "new", "nobody"));
    CHECK_EQ(c.fee({"RO", 1, 0}), 1500);
    CHECK(!is_refused(c, "new", "base"));
    CHECK(is_refused(c, "new"));
    CHECK(c.explain({"RO", 1, 0}) == (Parts{{"new", 1}, {"base", 1500}}));
}

TEST(StillTheOldFee) {
    const FeeCalculator c = legacy_calculator();
    for (const char* country : {"RO", "HU", "FR"})
        for (long grams = 1; grams < 4'000; grams += 9) {
            const Parcel p{country, grams, grams * 50, grams % 2 == 0, grams % 3 == 0, grams % 5 != 0};
            CHECK_EQ(c.fee(p), legacy_fee(p));
        }
}

TEST(CopiesAndNothingLeft) {
    FeeCalculator a = legacy_calculator();
    const FeeCalculator b = a;
    for (const char* name : {"base", "weight", "express", "insurance", "fragile", "member"}) CHECK(a.remove_step(name));
    CHECK(a.explain({"RO", 1, 0}).empty());
    CHECK_EQ(a.fee({"RO", 1, 0}), 0);
    CHECK_EQ(b.fee({"RO", 1, 0}), 1500);
    a.add_step("base", [](const Parcel& p, const Zone& zone, long fee) { return zone.base + p.grams + fee; });
    CHECK_EQ(a.fee({"RO", 5, 0}), 1505);
}
