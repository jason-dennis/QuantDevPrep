#pragma once
#include <cstdint>
#include <optional>

using Millis = std::int64_t;

class RollingStats {
public:
    // window: how long a trade counts, in milliseconds.
    explicit RollingStats(Millis window) { (void)window; }

    // time: when the trade happened. Times never go backwards.
    void on_trade(Millis time, std::int64_t price, std::int64_t quantity) {
        (void)time;
        (void)price;
        (void)quantity;
    }

    // The average price, weighted by quantity, of the trades in the window at the
    // time `now`. nullopt if there are none.
    std::optional<double> vwap(Millis now) {
        (void)now;
        return std::nullopt;
    }

    // The sum of the quantities of the trades in the window.
    std::int64_t volume(Millis now) {
        (void)now;
        return 0;
    }
};
