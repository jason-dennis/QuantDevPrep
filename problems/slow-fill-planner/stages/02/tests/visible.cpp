#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

#include "fill_planner.h"
#include "test.h"

using Venue = std::optional<std::size_t>;

TEST(WhichVenueNow) {
    const FillPlanner planner({{0.5, 0.5}, {0.2, 0.3, 0.5}}, 10, 10);
    CHECK(planner.next_venue(2, 2) == Venue(1));
    CHECK(planner.next_venue(1, 1) == Venue(0));
    CHECK(planner.next_venue(5, 2) == std::nullopt);
    CHECK(planner.next_venue(0, 3) == std::nullopt);
    CHECK(planner.next_venue(3, 0) == std::nullopt);
    CHECK(std::abs(planner.chance(2, 2) - 0.75) < 1e-9);
    CHECK(std::abs(planner.chance(0, 0) - 1.0) < 1e-9);
}

TEST(ManyQuestions) {
    const FillPlanner planner({{0.5, 0.5}, {0.2, 0.3, 0.5}}, 500, 500);
    double sum = 0;
    for (int i = 0; i < 1'000'000; ++i) sum += planner.chance(i % 501, (i / 501) % 501);
    CHECK(sum > 0);
}
