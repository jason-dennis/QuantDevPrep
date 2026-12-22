#pragma once
#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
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

class FillPlanner {
public:
    FillPlanner(Venues venues, int max_lots, int max_tries) : venues_(std::move(venues)) {
        if (max_lots < 0 || max_tries < 0) throw std::invalid_argument("FillPlanner");
        Row row(static_cast<std::size_t>(max_lots) + 1);
        row[0].chance = 1.0;
        std::vector<double> chance(row.size(), 0.0);
        chance[0] = 1.0;
        rows_.push_back(row);
        for (int t = 0; t < max_tries; ++t) {
            for (std::size_t n = 1; n < row.size(); ++n) row[n] = best_step(chance, n);
            for (std::size_t n = 1; n < row.size(); ++n) chance[n] = row[n].chance;
            rows_.push_back(row);
        }
    }

    double chance(int lots, int tries) const { return step(lots, tries).chance; }

    std::optional<std::size_t> next_venue(int lots, int tries) const {
        const int venue = step(lots, tries).venue;
        return venue < 0 ? std::nullopt : std::optional(static_cast<std::size_t>(venue));
    }

    double best_profit(int lots, int tries, double reward, const std::vector<double>& costs) const {
        step(lots, tries);  // checks the limits
        // With fewer tries, we can only do worse, so value[n] never falls.
        std::vector<double> value(static_cast<std::size_t>(lots) + 1, 0.0);
        value[0] = std::max(0.0, reward);
        std::vector<double> next = value;
        for (int t = 0; t < tries; ++t) {
            for (std::size_t n = 1; n < value.size(); ++n) {
                double best = 0.0;  // stop here
                for (std::size_t v = 0; v < venues_.size(); ++v)
                    best = std::max(best, detail::value_of_try(venues_[v], value, n) - costs[v]);
                next[n] = best;
            }
            value.swap(next);
        }
        return value.back();
    }

private:
    struct Step {
        double chance = 0.0;
        int venue = -1;
    };
    using Row = std::vector<Step>;

    const Step& step(int lots, int tries) const {
        if (lots < 0 || tries < 0) throw std::out_of_range("FillPlanner");
        return rows_.at(static_cast<std::size_t>(tries)).at(static_cast<std::size_t>(lots));
    }

    Step best_step(const std::vector<double>& chance, std::size_t lots) const {
        Step best;
        for (std::size_t v = 0; v < venues_.size(); ++v) {
            const double value = detail::value_of_try(venues_[v], chance, lots);
            // Rounding errors must not decide between two venues that are equal.
            if (value > best.chance + 1e-12) best = {value, static_cast<int>(v)};
        }
        return best;
    }

    Venues venues_;
    std::vector<Row> rows_;  // [tries][lots]
};
