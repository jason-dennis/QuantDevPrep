#pragma once
#include "market.h"

class Strategy {
public:
    // Is called for every event. position: how many pieces you have, negative if you have sold more
    Quote on_event(const Event& event, int position) {
        (void)event;
        (void)position;
        return {};
    }
};
