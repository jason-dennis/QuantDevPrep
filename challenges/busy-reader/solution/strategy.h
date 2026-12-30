#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "market.h"

// Publishes the symbol with the highest urgency. A tree finds it without looking at
// all symbols: each node knows the larger one of its two children.
class Strategy {
public:
    Strategy(const std::vector<double>& weights, const std::vector<int>& prices)
        : symbols_(weights.size()), urgency_(2 * kLeaves, 0.0) {
        for (std::size_t s = 0; s < weights.size(); ++s) {
            symbols_[s].weight = weights[s];
            symbols_[s].price = symbols_[s].published = prices[s];
            symbols_[s].average = prices[s];
        }
    }

    void on_price(int symbol, int price) {
        ++time_;
        Symbol& s = symbols_[static_cast<std::size_t>(symbol)];
        const double move = price - s.price;
        s.moves += 1;
        // How far the price gets is what counts, not how much it shakes. A price that
        // jumps between two values has large moves, but its average stays.
        s.average += 0.15 * (price - s.average);
        s.squares += 0.05 * (move * move - s.squares);
        s.price = price;
        update(symbol, s);
    }

    int publish() {
        if (urgency_[1] <= 0) return kNothing;
        std::size_t node = 1;
        while (node < kLeaves) node = 2 * node + (urgency_[2 * node + 1] > urgency_[2 * node] ? 1 : 0);
        const int symbol = static_cast<int>(node - kLeaves);
        Symbol& s = symbols_[node - kLeaves];
        s.published = s.price;
        update(symbol, s);
        return symbol;
    }

private:
    static constexpr std::size_t kLeaves = 32'768;

    struct Symbol {
        double weight = 0;
        int price = 0;
        int published = 0;
        double average = 0;
        double squares = 4;
        double moves = 0;
    };

    void update(int symbol, const Symbol& s) {
        // The error that is left after a while: a large part of a jump goes away by itself.
        const double error = std::abs(s.price - s.published);
        const double lasting = std::abs(s.average - s.published);
        const double useful = std::min(error, 0.5 * error + 0.5 * lasting);
        // A symbol that changes all the time is wrong again very soon.
        const double speed = (s.moves + 2) / static_cast<double>(time_ + 2'000) * s.squares;
        std::size_t node = kLeaves + static_cast<std::size_t>(symbol);
        urgency_[node] = s.weight * useful * useful / std::sqrt(speed * std::sqrt(speed));
        for (node /= 2; node > 0; node /= 2) urgency_[node] = std::max(urgency_[2 * node], urgency_[2 * node + 1]);
    }

    std::vector<Symbol> symbols_;
    std::vector<double> urgency_;
    long time_ = 0;
};
