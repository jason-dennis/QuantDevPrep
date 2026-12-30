#pragma once
#include <cmath>
#include <cstddef>
#include <unordered_set>
#include <vector>

#include "market.h"

// Sends the most valuable request first, and keeps the last messages for something better.
class Strategy {
public:
    void on_request(const Request& request, int now) {
        if (request.kind == Kind::New) {
            waiting_.push_back({request, now});
            return;
        }
        // Not sent yet: forget both, without any message.
        for (std::size_t i = 0; i < waiting_.size(); ++i) {
            if (waiting_[i].request.id != request.order) continue;
            remove(i);
            return;
        }
        if (sent_.erase(request.order) > 0) waiting_.push_back({request, now});
    }

    int next(int now, int free) {
        std::size_t best = 0;
        double highest = 0;
        for (std::size_t i = 0; i < waiting_.size();) {
            const Request& r = waiting_[i].request;
            const double left = r.value * std::exp(-(now - waiting_[i].time) / r.patience);
            if (left < kWorthless) {
                remove(i);
                continue;
            }
            if (left > highest && left > price(free)) {
                highest = left;
                best = i;
            }
            ++i;
        }
        if (highest <= 0) return kNothing;
        const Request r = waiting_[best].request;
        remove(best);
        if (r.kind == Kind::New) sent_.insert(r.id);
        return r.id;
    }

private:
    static constexpr double kWorthless = 0.3;

    struct Waiting {
        Request request;
        int time;
    };

    // The fewer messages are left, the more a request must be worth.
    static double price(int free) { return 20.0 * std::pow(1.0 - (free - 1.0) / kBudget, 5); }

    void remove(std::size_t i) {
        waiting_[i] = waiting_.back();
        waiting_.pop_back();
    }

    std::vector<Waiting> waiting_;
    std::unordered_set<int> sent_;
};
