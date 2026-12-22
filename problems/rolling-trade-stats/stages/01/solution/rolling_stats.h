#pragma once
#include <cstdint>
#include <deque>
#include <optional>
#include <stdexcept>

using Millis = std::int64_t;

class RollingStats {
public:
    explicit RollingStats(Millis window) : window_(window) {
        if (window <= 0) throw std::invalid_argument("RollingStats: window");
    }

    void on_trade(Millis time, std::int64_t price, std::int64_t quantity) {
        expire(time);
        trades_.push_back({time, price, quantity});
        volume_ += quantity;
        value_ += price * quantity;
    }

    std::optional<double> vwap(Millis now) {
        expire(now);
        if (volume_ == 0) return std::nullopt;
        return static_cast<double>(value_) / static_cast<double>(volume_);
    }

    std::int64_t volume(Millis now) {
        expire(now);
        return volume_;
    }

private:
    struct Trade {
        Millis time;
        std::int64_t price;
        std::int64_t quantity;
    };

    void expire(Millis now) {
        while (!trades_.empty() && trades_.front().time <= now - window_) {
            const Trade& t = trades_.front();
            volume_ -= t.quantity;
            value_ -= t.price * t.quantity;
            trades_.pop_front();
        }
    }

    Millis window_;
    std::deque<Trade> trades_;  // oldest first
    std::int64_t volume_ = 0;
    std::int64_t value_ = 0;    // sum of price * quantity, exact in integers
};
