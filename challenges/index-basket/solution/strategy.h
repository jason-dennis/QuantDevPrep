#pragma once
#include <algorithm>
#include <vector>

#include "market.h"

// Compares the premium with its slow average, and only changes the position if it
// is worth the costs.
class Strategy {
public:
    Strategy(const std::vector<double>& weights, const std::vector<int>& prices, int index)
        : weights_(weights), prices_(prices), index_(index) {
        for (std::size_t i = 0; i < prices.size(); ++i) basket_ += weights[i] * prices[i];
    }

    int on_update(const PriceUpdate& update) {
        if (update.stock != kIndex) {
            // Only the difference counts, so one update does not depend on the number of stocks.
            const std::size_t s = static_cast<std::size_t>(update.stock);
            basket_ += weights_[s] * (update.price - prices_[s]);
            prices_[s] = update.price;
            return position_;
        }
        index_ = update.price;
        const double premium = index_ - basket_;
        average_ += (premium - average_) * std::max(1.0 / ++count_, 1.0 / 7'000);
        // Every change costs money, so only move when the premium is far away. Then take
        // everything, and keep it until the premium is far away on the other side.
        const double distance = premium - average_;
        if (distance > kFar) position_ = -kMaxPosition;
        else if (distance < -kFar) position_ = kMaxPosition;
        return position_;
    }

private:
    static constexpr double kFar = 58;

    std::vector<double> weights_;
    std::vector<int> prices_;
    double basket_ = 0;
    double average_ = 0;
    int count_ = 0;
    int index_;
    int position_ = 0;
};
