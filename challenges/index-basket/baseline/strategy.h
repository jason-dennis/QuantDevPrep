#pragma once
#include <vector>

#include "market.h"

// Sells far above the stocks, buys far below, and closes near zero
class Strategy {
public:
    Strategy(const std::vector<double>& weights, const std::vector<int>& prices, int index)
        : weights_(weights), prices_(prices), index_(index) {
        for (std::size_t i = 0; i < prices.size(); ++i) basket_ += weights[i] * prices[i];
    }

    int on_update(const PriceUpdate& update) {
        if (update.stock == kIndex) {
            index_ = update.price;
        } else {
            const std::size_t s = static_cast<std::size_t>(update.stock);
            basket_ += weights_[s] * (update.price - prices_[s]);
            prices_[s] = update.price;
        }
        const double premium = index_ - basket_;
        if (premium > 100) position_ = -kMaxPosition / 2;
        else if (premium < -100) position_ = kMaxPosition / 2;
        else if (premium > -10 && premium < 10) position_ = 0;
        return position_;
    }

private:
    std::vector<double> weights_;
    std::vector<int> prices_;
    double basket_ = 0;
    int index_;
    int position_ = 0;
};
