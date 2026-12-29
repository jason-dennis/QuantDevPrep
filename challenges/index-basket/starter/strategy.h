#pragma once
#include <vector>

#include "market.h"

class Strategy {
public:
    // weights: how much of each stock is in one index. prices and index: the first prices of the day
    Strategy(const std::vector<double>& weights, const std::vector<int>& prices, int index) {
        (void)weights;
        (void)prices;
        (void)index;
    }

    // Returns the position that you want to have now, from -100 to 100.
    int on_update(const PriceUpdate& update) {
        (void)update;
        return 0;
    }
};
