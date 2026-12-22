#include <cmath>
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>

#include "fill_planner.h"
#include "test.h"

namespace {
template <class Error>
bool throws(const std::function<void()>& call) {
    try {
        call();
    } catch (const Error&) {
        return true;
    }
    return false;
}
}  // namespace

TEST(Limits) {
    const FillPlanner planner({{0.5, 0.5}}, 3, 2);
    CHECK(throws<std::out_of_range>([&] { planner.chance(4, 1); }));
    CHECK(throws<std::out_of_range>([&] { planner.chance(1, 3); }));
    CHECK(throws<std::out_of_range>([&] { planner.next_venue(-1, 1); }));
    CHECK(throws<std::out_of_range>([&] { planner.next_venue(1, -1); }));
    CHECK(throws<std::invalid_argument>([] { FillPlanner({}, -1, 0); }));
    CHECK(planner.chance(3, 2) == 0.0);
}

TEST(TheFirstOfEqualVenues) {
    // 0.1 + 0.2 is not exactly 0.3 in a double.
    const FillPlanner planner({{0.7, 0.3}, {0.7, 0.1 + 0.2}, {0.7, 0.3}}, 1, 3);
    for (int tries = 1; tries <= 3; ++tries) CHECK(planner.next_venue(1, tries) == std::optional<std::size_t>(0));
}

TEST(SameAsTheFunction) {
    const std::vector<std::vector<double>> venues{{0.5, 0.5}, {0.6, 0.0, 0.0, 0.4}, {0.1, 0.2, 0.7}, {1.0}};
    const FillPlanner planner(venues, 30, 20);
    for (int lots = 0; lots <= 30; ++lots)
        for (int tries = 0; tries <= 20; ++tries) {
            const double chance = planner.chance(lots, tries);
            CHECK(std::abs(chance - best_chance(lots, tries, venues)) < 1e-9);
            const auto venue = planner.next_venue(lots, tries);
            CHECK_EQ(venue.has_value(), lots > 0 && chance > 1e-9);
            if (!venue) continue;
            // The chosen venue really leads to this chance.
            double value = 0;
            for (int got = 0; got < static_cast<int>(venues[*venue].size()) && got <= lots; ++got)
                value += venues[*venue][static_cast<std::size_t>(got)] * planner.chance(lots - got, tries - 1);
            CHECK(std::abs(value - chance) < 1e-9);
        }
}
