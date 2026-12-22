#pragma once
#include <cstdint>
#include <optional>

using Millis = std::int64_t;

class RollingStats {
public:
    explicit RollingStats(Millis window) { (void)window; }

    void on_trade(Millis time, std::int64_t price, std::int64_t quantity) {
        (void)time;
        (void)price;
        (void)quantity;
    }

    std::optional<double> vwap(Millis now) {
        (void)now;
        return std::nullopt;
    }

    std::int64_t volume(Millis now) {
        (void)now;
        return 0;
    }
};
