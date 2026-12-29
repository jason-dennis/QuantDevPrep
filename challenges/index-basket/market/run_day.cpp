#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr int kUpdates = 1'000'000;
    constexpr int kStocks = 2'000;
    qdp::Random random(seed);
    std::vector<double> weights(kStocks);
    std::vector<int> prices(kStocks);
    double sum = 0;
    for (double& w : weights) sum += w = random.exponential(1) + 0.05;
    for (double& w : weights) w /= sum;
    double basket = 0;
    for (std::size_t i = 0; i < kStocks; ++i) {
        prices[i] = random.between(2'000, 60'000);
        basket += weights[i] * prices[i];
    }
    double premium = 0;  // how far the index is away from its stocks
    double normal_premium = 0;
    int index = static_cast<int>(std::lround(basket));
    Strategy strategy(weights, prices, index);
    qdp::Wealth wealth(kUpdates);
    double cash = 0;
    int position = 0;
    long changes = 0;
    for (int i = 0; i < kUpdates; ++i) {
        PriceUpdate update;
        const double u = random.uniform(), shock = random.normal();
        const int stock = random.between(0, kStocks - 1);
        if (u < 0.1) {
            premium += 0.003 * (normal_premium - premium) + 3.0 * shock;
            normal_premium += 0.15 * random.normal();
            index = static_cast<int>(std::lround(basket + premium));
            update = {kIndex, index};
        } else {
            const std::size_t s = static_cast<std::size_t>(stock);
            const int price = std::max(100, prices[s] + static_cast<int>(std::lround(shock * prices[s] * 0.0004)));
            basket += weights[s] * (price - prices[s]);
            prices[s] = price;
            update = {stock, price};
        }
        const int target = strategy.on_update(update);
        if (target < -kMaxPosition || target > kMaxPosition) throw std::runtime_error("on_update: the position is too large");
        const int change = target - position;
        if (change != 0) {
            // One unit: one index bought, and its stocks sold
            cash -= change * (index - basket) + std::abs(change) * kCost;
            changes += std::abs(change);
            position = target;
        }
        wealth.add((cash + position * (index - basket)) / 100);
    }
    return {wealth.profit() - 0.5 * wealth.drawdown(),
            {{"Profit in dollars", wealth.profit()},
             {"Largest loss from a peak", wealth.drawdown()},
             {"Units traded", static_cast<double>(changes)},
             {"Costs in dollars", static_cast<double>(changes) * kCost / 100}},
            wealth.chart()};
}
