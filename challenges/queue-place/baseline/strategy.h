#pragma once
#include "market.h"

// Always waits in the queue
class Strategy {
public:
    Action decide(const View& view) { return view.ahead < 0 ? Action::Join : Action::Wait; }
};
