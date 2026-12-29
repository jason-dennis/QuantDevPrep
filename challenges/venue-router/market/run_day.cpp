#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

namespace {
constexpr int kOrders = 10'000;
// The usual number of shares at each venue, and how often it is a good or a bad time
constexpr std::array<double, kVenues> kUsual = {1'500, 700, 450, 350, 200};
constexpr std::array<double, kVenues> kChange = {0.002, 0.004, 0.006, 0.01, 0.01};
}  // namespace

qdp::DayResult run_day(std::uint64_t seed) {
    qdp::Random random(seed);
    Strategy strategy;
    std::array<double, kVenues> size;  // changes over the day
    for (std::size_t v = 0; v < kVenues; ++v) size[v] = kUsual[v] * (0.5 + random.uniform());
    double fees = 0, messages = 0;
    long shares = 0, missed = 0;
    std::vector<double> chart;
    double recent_cost = 0;
    long recent_shares = 0;
    for (int i = 0; i < kOrders; ++i) {
        for (std::size_t v = 0; v < kVenues; ++v)
            if (random.chance(kChange[v])) size[v] = kUsual[v] * (random.chance(0.4) ? 0.1 : 0.4 + 1.4 * random.uniform());
        const int quantity = 100 * random.between(1, 20);
        const Shares parts = strategy.route(quantity);
        Shares bought{};
        int sum = 0, total = 0;
        double cost = 0;
        for (std::size_t v = 0; v < kVenues; ++v) {
            // Always draw the same random numbers, no matter what the strategy does.
            const int available = static_cast<int>(random.exponential(size[v]));
            if (parts[v] < 0 || parts[v] > quantity) throw std::runtime_error("route: a part is negative or too large");
            sum += parts[v];
            if (parts[v] == 0) continue;
            bought[v] = std::min(parts[v], available);
            total += bought[v];
            cost += bought[v] * kFees[v] + kMessage;
            fees += bought[v] * kFees[v];
            messages += kMessage;
        }
        if (sum > quantity) throw std::runtime_error("route: the parts are more than the order");
        cost += (quantity - total) * kMissedShare;
        missed += quantity - total;
        shares += quantity;
        strategy.on_result(parts, bought);
        recent_cost += cost;
        recent_shares += quantity;
        if ((i + 1) % 100 == 0) {
            chart.push_back(-recent_cost / static_cast<double>(recent_shares));
            recent_cost = 0;
            recent_shares = 0;
        }
    }
    const double n = static_cast<double>(shares);
    const double miss = static_cast<double>(missed);
    return {-(fees + messages + miss * kMissedShare) / n,
            {{"Missed shares in %", 100 * miss / n}, {"Fees per share", fees / n}, {"Messages per share", messages / n}},
            chart};
}
