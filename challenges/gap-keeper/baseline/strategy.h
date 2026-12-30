#pragma once
#include "market.h"

// Asks for every missing packet at once
class Strategy {
public:
    Action on_gap(const Gap& gap) { return gap.asked ? Action::Wait : Action::Ask; }
};
