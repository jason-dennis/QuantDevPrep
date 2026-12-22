#include <cmath>
#include <functional>
#include <random>
#include <vector>

#include "fill_planner.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-9; }
}  // namespace

TEST(TooManyLotsIsALoss) {
    CHECK(close(best_chance(1, 9, {{0.0, 0.0, 1.0}}), 0.0));
    CHECK(close(best_chance(5, 9, {{0.0, 0.0, 1.0}}), 0.0));
    CHECK(close(best_chance(6, 3, {{0.0, 0.0, 1.0}}), 1.0));
    CHECK(close(best_chance(6, 2, {{0.0, 0.0, 1.0}}), 0.0));
}

TEST(OnlyLongRowsOfLuck) {
    CHECK(close(best_chance(20, 20, {{0.5, 0.5}}), std::pow(0.5, 20)));
    CHECK(close(best_chance(1, 30, {{0.9, 0.1}}), 1 - std::pow(0.9, 30)));
}

TEST(CompareWithTheDefinition) {
    std::mt19937 random(2);
    for (int round = 0; round < 60; ++round) {
        std::vector<std::vector<double>> venues(random() % 4);
        for (auto& venue : venues) {
            double sum = 0;
            for (std::size_t j = 0; j < 1 + random() % 4; ++j) sum += venue.emplace_back(static_cast<double>(random() % 5));
            if (sum == 0) sum = venue[0] = 1;
            for (double& p : venue) p /= sum;
        }
        const std::function<double(int, int)> simple = [&](int lots, int tries) {
            if (lots == 0) return 1.0;
            if (lots < 0 || tries == 0) return 0.0;
            double best = 0;
            for (const auto& venue : venues) {
                double value = 0;
                for (std::size_t j = 0; j < venue.size(); ++j)
                    value += venue[j] * simple(lots - static_cast<int>(j), tries - 1);
                best = std::max(best, value);
            }
            return best;
        };
        for (int lots = 0; lots < 5; ++lots)
            for (int tries = 0; tries < 4; ++tries)
                CHECK(close(best_chance(lots, tries, venues), simple(lots, tries)));
    }
}

TEST(FewLotsAndManyTries) { CHECK(best_chance(1, 100'000, {{0.999, 0.001}, {0.5, 0.0, 0.5}}) > 0.9999); }
