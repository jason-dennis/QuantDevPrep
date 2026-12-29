#pragma once
#include "market.h"

class Strategy {
public:
    // How many of these shares go to each venue
    Shares route(int quantity) {
        Shares parts{};
        parts[0] = quantity;
        return parts;
    }

    // Is called after every route: what you have sent, and what was really bought
    void on_result(const Shares& sent, const Shares& bought) {
        (void)sent;
        (void)bought;
    }
};
