#include <cmath>
#include <vector>

#include "fill_planner.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-9; }
}  // namespace

TEST(ProfitOfTheExample) {
    const FillPlanner planner({{0.5, 0.5}, {0.2, 0.3, 0.5}}, 5, 5);
    CHECK(close(planner.best_profit(2, 1, 100, {10, 20}), 30));
    CHECK(close(planner.best_profit(2, 1, 100, {10, 60}), 0));
    CHECK(close(planner.best_profit(0, 3, 100, {10, 20}), 100));
    CHECK(close(planner.best_profit(2, 0, 100, {10, 20}), 0));
}
