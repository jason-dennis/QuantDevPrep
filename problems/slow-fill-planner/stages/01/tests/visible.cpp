#include <cmath>
#include <vector>

#include "fill_planner.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-9; }
const std::vector<std::vector<double>> kVenues{{0.5, 0.5}, {0.2, 0.3, 0.5}};
}  // namespace

TEST(ExampleFromTheDescription) {
    CHECK(close(best_chance(2, 2, kVenues), 0.75));
    CHECK(close(best_chance(2, 1, kVenues), 0.5));
    CHECK(close(best_chance(1, 1, kVenues), 0.5));
}

TEST(NothingToDo) {
    CHECK(close(best_chance(0, 0, kVenues), 1.0));
    CHECK(close(best_chance(0, 5, kVenues), 1.0));
    CHECK(close(best_chance(3, 0, kVenues), 0.0));
    CHECK(close(best_chance(3, 5, {}), 0.0));
}

TEST(ManyLotsAndTries) {
    const double chance = best_chance(1'000, 1'000, kVenues);
    CHECK(chance > 0.99 && chance <= 1.0 + 1e-9);
}
