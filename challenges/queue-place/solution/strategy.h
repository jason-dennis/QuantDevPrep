#pragma once
#include "market.h"

// Waits in the queue, but buys at once when the price will probably rise first.
class Strategy {
public:
    Action decide(const View& view) {
        const int ahead = view.ahead < 0 ? view.bid_size : view.ahead;
        // Near the front, a rising price is less likely to come first.
        const double danger = (ahead + 10.0) / (view.ask_size + 1.0);
        if (view.left <= 3 || danger > kDanger) return Action::Take;
        return view.ahead < 0 ? Action::Join : Action::Wait;
    }

private:
    static constexpr double kDanger = 3;
};
