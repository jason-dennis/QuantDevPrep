#include <deque>
#include <stdexcept>

#include "market.h"
#include "score.h"
#include "strategy.h"

qdp::DayResult run_day(std::uint64_t seed) {
    constexpr int kMilliseconds = 600'000;  // ten minutes
    qdp::Random random(seed);
    Strategy strategy;
    struct State {
        Request request;
        int time;
        bool sent = false;
        bool cancelled = false;
    };
    std::vector<State> all;
    std::vector<std::pair<int, int>> later;  // when an order will be cancelled
    std::deque<int> sent;                    // the times of the last messages
    double earned = 0, mistakes = 0;
    int messages = 0, wrong = 0;
    bool storm = false;
    std::vector<double> chart;
    const auto later_first = [](const auto& a, const auto& b) { return a > b; };
    const auto add = [&](Request request, int now) {
        request.id = static_cast<int>(all.size());
        all.push_back({request, now});
        strategy.on_request(request, now);
    };
    for (int now = 0; now < kMilliseconds; ++now) {
        // Calm times and storms. In a storm, there is far more to send than the exchange allows.
        if (random.chance(storm ? 0.0004 : 0.0001)) storm = !storm;
        if (random.chance(storm ? 0.06 : 0.012)) {
            const double kind = random.uniform();
            // Many small ones, and a few that are worth a lot
            const double value = kind < 0.7 ? 1 + random.exponential(4) : kind < 0.95 ? 5 + random.exponential(15) : 40 + random.exponential(60);
            const double patience = random.chance(0.4) ? 5 + random.exponential(30) : 200 + random.exponential(2'000);
            add({0, Kind::New, -1, value, patience}, now);
            if (random.chance(0.45)) {
                later.emplace_back(now + 1 + static_cast<int>(random.exponential(1'500)), static_cast<int>(all.size()) - 1);
                std::push_heap(later.begin(), later.end(), later_first);
            }
        }
        while (!later.empty() && later.front().first <= now) {
            const std::size_t order = static_cast<std::size_t>(later.front().second);
            std::pop_heap(later.begin(), later.end(), later_first);
            later.pop_back();
            all[order].cancelled = true;
            // An order that nobody wants any more is dangerous.
            Request cancel{0, Kind::Cancel, static_cast<int>(order), 4 + 0.8 * all[order].request.value, 400};
            add(cancel, now);
        }
        while (!sent.empty() && sent.front() <= now - kWindow) sent.pop_front();
        while (static_cast<int>(sent.size()) < kBudget) {
            const int choice = strategy.next(now, kBudget - static_cast<int>(sent.size()));
            if (choice == kNothing) break;
            if (choice < 0 || choice >= static_cast<int>(all.size())) throw std::runtime_error("next: there is no such request");
            State& state = all[static_cast<std::size_t>(choice)];
            if (state.sent) throw std::runtime_error("next: this request was already sent");
            state.sent = true;
            sent.push_back(now);
            ++messages;
            const Request& r = state.request;
            if (r.kind == Kind::New && state.cancelled) {
                mistakes += r.value;  // the customer did not want this any more
                ++wrong;
            } else if (r.kind == Kind::New || all[static_cast<std::size_t>(r.order)].sent) {
                earned += r.value * std::exp(-(now - state.time) / r.patience);
            } else {
                ++wrong;  // the exchange does not know this order
            }
        }
        if ((now + 1) % 3'000 == 0) chart.push_back(earned - mistakes);
    }
    return {(earned - mistakes) / static_cast<double>(all.size()),
            {{"Earned value", earned}, {"Lost by mistakes", mistakes}, {"Requests", static_cast<double>(all.size())},
             {"Messages", static_cast<double>(messages)}, {"Useless messages", static_cast<double>(wrong)}},
            chart};
}
