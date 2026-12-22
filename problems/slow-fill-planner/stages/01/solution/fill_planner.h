#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

using Venues = std::vector<std::vector<double>>;  // [venue][lots] -> probability

namespace detail {

// What one try at this venue is worth, if next[n] is the value of having n lots left.
// Too many lots are worth nothing.
inline double value_of_try(const std::vector<double>& venue, const std::vector<double>& next, std::size_t lots) {
    const std::size_t end = std::min(venue.size(), lots + 1);
    double sum = 0.0;
    for (std::size_t got = 0; got < end; ++got) sum += venue[got] * next[lots - got];
    return sum;
}

}  // namespace detail

inline double best_chance(int lots, int tries, const Venues& venues) {
    // chance[n] is the chance with n lots left. It begins with no tries at all.
    std::vector<double> chance(static_cast<std::size_t>(lots) + 1, 0.0);
    chance[0] = 1.0;
    std::vector<double> next = chance;
    for (int t = 0; t < tries; ++t) {
        for (std::size_t n = 1; n < chance.size(); ++n) {
            double best = 0.0;
            for (const auto& venue : venues) best = std::max(best, detail::value_of_try(venue, chance, n));
            next[n] = best;
        }
        chance.swap(next);
    }
    return chance.back();
}
