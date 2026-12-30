#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr int kTasks = 3'000;
    qdp::Random random(seed);
    Strategy strategy;
    double costs = 0, recent = 0;
    int waited = 0, taken = 0, late = 0;
    std::vector<double> chart;
    double mood = 0;  // more buyers or more sellers. Nobody can see it
    for (int task = 0; task < kTasks; ++task) {
        int bid = 0;
        int bid_size = random.between(5, 40), ask_size = random.between(5, 40);
        int ahead = -1;
        double cost = 0;
        bool done = false;
        for (int left = kEvents; left > 0; --left) {
            const double kind = random.uniform(), place = random.uniform(), shock = random.normal();
            const int size = 1 + static_cast<int>(random.exponential(3));
            const int fresh = random.between(10, 40), thin = random.between(2, 12);
            mood += -0.01 * mood + 0.1 * shock;
            if (!done) {
                const Action action = strategy.decide({bid, bid_size, ask_size, ahead, left});
                if (action == Action::Take) {
                    cost = bid + 1 + kTakeFee;
                    ++taken;
                    done = true;
                } else if (action == Action::Join) {
                    if (ahead >= 0) --bid_size;
                    ahead = bid_size;
                    ++bid_size;
                } else if (action != Action::Wait) {
                    throw std::runtime_error("decide: this is not an action");
                }
            }
            if (done) continue;  // the random numbers still have to be the same for the next task

            const double buyers = 0.5 + 0.4 * std::tanh(mood);
            if (kind < 0.5) {  // new orders of others
                if (place < buyers) bid_size += size;
                else ask_size += size;
            } else if (kind < 0.8) {  // others cancel
                if (place < buyers) {
                    ask_size -= std::min(size, ask_size);
                } else {
                    const int others = bid_size - (ahead >= 0 ? 1 : 0);
                    const int gone = std::min(size, others);
                    // Mostly from the end of the queue: whoever is at the front stays.
                    const int behind = others - std::max(ahead, 0);
                    if (ahead >= 0) ahead -= std::clamp(static_cast<int>(std::lround(gone * place * 0.6)), std::max(0, gone - behind), std::min(gone, ahead));
                    bid_size -= gone;
                }
            } else {  // somebody trades at once
                const int many = 2 * size;
                if (place < buyers) {
                    ask_size -= std::min(many, ask_size);
                } else {
                    if (ahead >= 0 && many > ahead) {
                        cost = bid;
                        ++waited;
                        done = true;
                        continue;
                    }
                    if (ahead >= 0) ahead -= many;
                    bid_size -= std::min(many, bid_size);
                }
            }
            if (ask_size == 0) {  // the price rises, and an old order is too low now
                ++bid;
                bid_size = thin;
                ask_size = fresh;
                ahead = -1;
            } else if (bid_size == 0) {
                --bid;
                bid_size = fresh;
                ask_size = thin;
                ahead = -1;
            }
        }
        if (!done) {
            cost = bid + 1 + kTakeFee + kTooLate;
            ++late;
        }
        costs += cost;
        recent += cost;
        if ((task + 1) % 30 == 0) {
            chart.push_back(-recent / 30);
            recent = 0;
        }
    }
    return {-100 * costs / kTasks,
            {{"Average price in ticks", costs / kTasks},
             {"Bought in the queue in %", 100.0 * waited / kTasks},
             {"Bought with Take in %", 100.0 * taken / kTasks},
             {"Too late in %", 100.0 * late / kTasks}},
            chart};
}
