#pragma once
#include "market.h"

class Strategy {
public:
    // Is called for each packet that arrives while something is missing.
    Action on_gap(const Gap& gap) {
        (void)gap;
        return Action::Skip;
    }
};
