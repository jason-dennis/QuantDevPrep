#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "market.h"

// Assumes that the number of shares at a venue is exponentially distributed, and
// estimates its mean out of the last results. Then every 100 shares go where the
// expected cost of one more share is the lowest.
class Strategy {
public:
    Shares route(int quantity) {
        Shares best{};
        double best_cost = 1e300;
        // Each message costs money, so try every group of venues.
        for (unsigned group = 1; group < (1u << kVenues); ++group) {
            Shares parts{};
            for (int left = quantity; left > 0; left -= kStep) {
                std::size_t choice = 0;
                double highest = -1;
                for (std::size_t v = 0; v < kVenues; ++v) {
                    if (!(group >> v & 1)) continue;
                    // The chance that there is still a share, times what we save with it
                    const double gain = std::exp(-(parts[v] + kStep / 2) / mean(v)) * (kMissedShare - kFees[v]);
                    if (gain > highest) {
                        highest = gain;
                        choice = v;
                    }
                }
                parts[choice] += kStep;
            }
            double cost = 0;
            for (std::size_t v = 0; v < kVenues; ++v)
                if (parts[v] > 0)
                    cost += kMessage + mean(v) * (1 - std::exp(-parts[v] / mean(v))) * (kFees[v] - kMissedShare);
            if (cost < best_cost) {
                best_cost = cost;
                best = parts;
            }
        }
        return best;
    }

    void on_result(const Shares& sent, const Shares& bought) {
        for (std::size_t v = 0; v < kVenues; ++v) {
            if (sent[v] == 0) {
                // We learn nothing here, so slowly forget and try it again some day.
                shares_[v] += (kStart[v] * misses_[v] - shares_[v]) * kForgetUnseen;
                continue;
            }
            // If everything was bought, there was at least this much. Only a miss shows the end.
            shares_[v] = shares_[v] * kKeep + bought[v];
            misses_[v] = misses_[v] * kKeep + (bought[v] < sent[v] ? 1 : 0);
        }
    }

private:
    static constexpr int kStep = 100;
    static constexpr double kKeep = 0.96;
    static constexpr double kForgetUnseen = 0.004;
    static constexpr std::array<double, kVenues> kStart = {1'500, 700, 450, 350, 200};

    double mean(std::size_t v) const { return (shares_[v] + kStart[v] * 2) / (misses_[v] + 2); }

    std::array<double, kVenues> shares_{};  // bought
    std::array<double, kVenues> misses_{};  // how often the venue had fewer than we wanted
};
