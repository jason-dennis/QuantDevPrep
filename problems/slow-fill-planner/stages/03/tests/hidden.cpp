#include <algorithm>
#include <cmath>
#include <functional>
#include <random>
#include <stdexcept>
#include <vector>

#include "fill_planner.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-9; }
}  // namespace

TEST(WithoutCosts) {
    const FillPlanner planner({{0.5, 0.5}, {0.2, 0.3, 0.5}}, 20, 20);
    for (int lots = 0; lots <= 20; ++lots)
        CHECK(close(planner.best_profit(lots, 15, 1.0, {0, 0}), planner.chance(lots, 15)));
}

TEST(LimitsStillCount) {
    const FillPlanner planner({{1.0}}, 2, 2);
    bool thrown = false;
    try {
        planner.best_profit(3, 1, 1.0, {0});
    } catch (const std::out_of_range&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(CompareProfitWithTheDefinition) {
    std::mt19937 random(5);
    for (int round = 0; round < 80; ++round) {
        std::vector<std::vector<double>> venues(1 + random() % 3);
        std::vector<double> costs;
        for (auto& venue : venues) {
            double sum = 0;
            for (std::size_t j = 0; j < 1 + random() % 4; ++j) sum += venue.emplace_back(static_cast<double>(random() % 5));
            if (sum == 0) sum = venue[0] = 1;
            for (double& p : venue) p /= sum;
            costs.push_back(static_cast<double>(random() % 30));
        }
        const std::function<double(int, int)> simple = [&](int lots, int tries) {
            if (lots == 0) return 100.0;
            if (lots < 0 || tries == 0) return 0.0;
            double best = 0;
            for (std::size_t v = 0; v < venues.size(); ++v) {
                double value = -costs[v];
                for (std::size_t j = 0; j < venues[v].size(); ++j)
                    value += venues[v][j] * simple(lots - static_cast<int>(j), tries - 1);
                best = std::max(best, value);
            }
            return best;
        };
        const FillPlanner planner(venues, 4, 4);
        for (int lots = 0; lots < 5; ++lots)
            for (int tries = 0; tries < 4; ++tries)
                CHECK(close(planner.best_profit(lots, tries, 100, costs), simple(lots, tries)));
    }
}
