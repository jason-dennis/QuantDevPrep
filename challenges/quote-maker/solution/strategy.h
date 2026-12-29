#pragma once
#include <algorithm>
#include <cmath>

#include "market.h"

// Guesses where the price is going, moves away from its own position, and quotes
// around this price.
class Strategy {
public:
    Quote on_event(const Event& event, int position) {
        // Trades of others tell us about the pressure, and so does the last movement.
        const double middle = (event.best_bid + event.best_ask) / 2.0;
        if (event.trade != Side::None) flow_ += event.trade == Side::Buy ? 1 : -1;
        flow_ *= 0.98;
        if (last_ > 0) movement_ = 0.98 * movement_ + (middle - last_);
        last_ = middle;
        const double fair = middle + 0.25 * flow_ + 0.05 * movement_ - 0.002 * position;

        Quote quote;
        quote.bid = std::min(static_cast<int>(std::floor(fair - kEdge)), event.best_ask - 1);
        quote.ask = std::max(static_cast<int>(std::ceil(fair + kEdge)), event.best_bid + 1);
        quote.bid_size = std::clamp(kMaxPosition - position, 0, 40);
        quote.ask_size = std::clamp(kMaxPosition + position, 0, 40);
        return quote;
    }

private:
    // Our own order is only taken when somebody knows more than we do, so keep a distance.
    static constexpr double kEdge = 2.0;

    double flow_ = 0;
    double movement_ = 0;
    double last_ = 0;
};
