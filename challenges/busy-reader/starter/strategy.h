#pragma once
#include <vector>

#include "market.h"

class Strategy {
public:
    // weights: how important each symbol is. prices: the first prices, already published
    Strategy(const std::vector<double>& weights, const std::vector<int>& prices) {
        (void)weights;
        (void)prices;
    }

    // The price of this symbol has changed.
    void on_price(int symbol, int price) {
        (void)symbol;
        (void)price;
    }

    // Which symbol is published now, or kNothing
    int publish() { return kNothing; }
};
