#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr int kEvents = 200'000;
    qdp::Random random(seed);
    Strategy strategy;
    qdp::Wealth wealth(kEvents);
    double fair = 10'000;   // nobody can see this
    double pressure = 0;    // more buyers or more sellers, also invisible
    std::int64_t time = 0;
    int half_spread = 2;
    int position = 0, largest = 0;
    double cash = 0;
    long traded = 0;
    Event event{0, 9'999, 10'002, Side::None, 0};
    for (int i = 0; i < kEvents; ++i) {
        const Quote quote = strategy.on_event(event, position);
        if (quote.bid_size < 0 || quote.ask_size < 0 || quote.bid_size > kMaxSize || quote.ask_size > kMaxSize)
            throw std::runtime_error("on_event: wrong size");
        // You cannot buy from the others here, only wait for somebody.
        if (quote.bid_size > 0 && quote.bid >= event.best_ask) throw std::runtime_error("on_event: the bid is too high");
        if (quote.ask_size > 0 && quote.ask <= event.best_bid) throw std::runtime_error("on_event: the ask is too low");
        if (quote.bid_size > 0 && quote.ask_size > 0 && quote.bid >= quote.ask)
            throw std::runtime_error("on_event: bid and ask have crossed");

        // Always draw the same random numbers, no matter what the strategy does.
        const double u = random.uniform(), who = random.uniform();
        const int size = random.between(1, 40);
        const double shock = random.normal(), pressure_shock = random.normal();
        const bool jump = random.chance(0.0002);
        const double jump_size = random.normal() * 12;
        time += 1 + static_cast<std::int64_t>(random.exponential(100'000));

        event.trade = Side::None;
        event.trade_size = 0;
        if (u < 0.3) {
            // The buyers come more often when the pressure is positive.
            const bool buyer = who < 0.5 + 0.4 * std::tanh(pressure);
            event.trade = buyer ? Side::Buy : Side::Sell;
            event.trade_size = size;
            int mine = 0;
            if (buyer && quote.ask_size > 0 && quote.ask <= event.best_ask) {
                // With the same price as the others, you get half of it.
                mine = quote.ask < event.best_ask ? size : size / 2;
                mine = std::min({mine, quote.ask_size, position + kMaxPosition});
                position -= mine;
                cash += mine * (quote.ask - kFee);
            } else if (!buyer && quote.bid_size > 0 && quote.bid >= event.best_bid) {
                mine = quote.bid > event.best_bid ? size : size / 2;
                mine = std::min({mine, quote.bid_size, kMaxPosition - position});
                position += mine;
                cash -= mine * (quote.bid + kFee);
            }
            traded += mine;
            pressure += buyer ? 0.03 : -0.03;
            // Whoever trades often knows something: the price moves against you.
            fair += (buyer ? 1 : -1) * 0.045 * size;
        }
        pressure += -0.02 * pressure + 0.04 * pressure_shock;
        fair += 0.2 * shock + 0.02 * pressure + (jump ? jump_size : 0);
        half_spread = random.chance(0.01) ? random.between(1, 3) : half_spread;
        event.time = time;
        event.best_bid = static_cast<int>(std::floor(fair)) - half_spread + 1;
        event.best_ask = static_cast<int>(std::floor(fair)) + half_spread;
        largest = std::max(largest, std::abs(position));
        wealth.add((cash + position * fair) / 100);
    }
    return {wealth.profit() - 0.5 * wealth.drawdown(),
            {{"Profit in dollars", wealth.profit()},
             {"Largest loss from a peak", wealth.drawdown()},
             {"Traded pieces", static_cast<double>(traded)},
             {"Largest position", static_cast<double>(largest)}},
            wealth.chart()};
}
