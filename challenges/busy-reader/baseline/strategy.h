#pragma once
#include <vector>

#include "market.h"

// One symbol after the other, again and again
class Strategy {
public:
    Strategy(const std::vector<double>&, const std::vector<int>&) {}

    void on_price(int, int) {}

    int publish() { return next_ = (next_ + 1) % kSymbols; }

private:
    int next_ = -1;
};
