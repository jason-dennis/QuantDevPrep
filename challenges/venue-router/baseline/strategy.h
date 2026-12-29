#pragma once
#include "market.h"

// The same share for every venue
class Strategy {
public:
    Shares route(int quantity) {
        Shares parts;
        parts.fill(quantity / kVenues);
        return parts;
    }

    void on_result(const Shares&, const Shares&) {}
};
