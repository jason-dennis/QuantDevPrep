#pragma once
#include "market.h"

class Strategy {
public:
    // What to do at this moment. Is called for each event until you have bought your piece.
    Action decide(const View& view) {
        (void)view;
        return Action::Wait;
    }
};
