#include <cstdlib>
#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr int kSteps = 300'000;
    constexpr int kChanges = 5;  // new prices in each step
    qdp::Random random(seed);
    std::vector<double> weight(kSymbols), reach(kSymbols);
    std::vector<int> middle(kSymbols), jump(kSymbols), size(kSymbols), price(kSymbols), published(kSymbols);
    double all = 0;
    for (std::size_t s = 0; s < kSymbols; ++s) {
        weight[s] = 0.2 + random.exponential(1);
        // A few symbols change very often, and most of them rarely.
        all += 1 / (20 + static_cast<double>(s));
        reach[s] = all;
        size[s] = random.between(1, 4);
        // Some prices only jump up and down between the same two values.
        jump[s] = random.chance(0.35) ? random.between(4, 12) : 0;
        price[s] = published[s] = middle[s] = random.between(1'000, 50'000);
    }
    // Which symbols are busy has nothing to do with their numbers.
    std::vector<int> order(kSymbols);
    for (std::size_t s = 0; s < kSymbols; ++s) order[s] = static_cast<int>(s);
    for (int s = kSymbols - 1; s > 0; --s)
        std::swap(order[static_cast<std::size_t>(s)], order[static_cast<std::size_t>(random.between(0, s))]);

    Strategy strategy(weight, price);
    double error = 0, sum = 0;
    long sent = 0, useless = 0;
    std::vector<double> chart;
    double recent = 0;
    const auto cost = [&](std::size_t s) { return weight[s] * std::abs(price[s] - published[s]); };
    for (int step = 0; step < kSteps; ++step) {
        for (int k = 0; k < kChanges; ++k) {
            const auto found = std::lower_bound(reach.begin(), reach.end(), random.uniform() * all);
            const std::size_t place = std::min<std::size_t>(static_cast<std::size_t>(found - reach.begin()), kSymbols - 1);
            const std::size_t s = static_cast<std::size_t>(order[place]);
            const double shock = random.normal();
            const bool up = random.chance(0.5);
            const int move = static_cast<int>(std::lround(shock * size[s]));
            // The jumping prices also have a middle, but it moves slowly.
            middle[s] += jump[s] > 0 ? (random.chance(0.05) ? move : 0) : move;
            const int next = middle[s] + (jump[s] > 0 && up ? jump[s] : 0);
            if (next == price[s]) continue;
            error -= cost(s);
            price[s] = next;
            error += cost(s);
            strategy.on_price(static_cast<int>(s), next);
        }
        const int choice = strategy.publish();
        if (choice < kNothing || choice >= kSymbols) throw std::runtime_error("publish: there is no such symbol");
        if (choice != kNothing) {
            const std::size_t s = static_cast<std::size_t>(choice);
            ++sent;
            if (price[s] == published[s]) ++useless;
            error -= cost(s);
            published[s] = price[s];
        }
        sum += error;
        recent += error;
        if ((step + 1) % 1'500 == 0) {
            chart.push_back(-recent / 1'500 / kSymbols);
            recent = 0;
        }
    }
    return {-sum / kSteps / kSymbols,
            {{"Average error", sum / kSteps / kSymbols},
             {"Published prices", static_cast<double>(sent)},
             {"Published without a change", static_cast<double>(useless)}},
            chart};
}
