#pragma once
#include "market.h"

// The same prices as the others, but only when they are very far apart
class Strategy {
public:
    Quote on_event(const Event& event, int position) {
        if (event.best_ask - event.best_bid < 5) return {};
        return {event.best_bid, position < 50 ? 10 : 0, event.best_ask, position > -50 ? 10 : 0};
    }
};
