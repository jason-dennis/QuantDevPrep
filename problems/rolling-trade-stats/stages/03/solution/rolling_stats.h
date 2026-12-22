#pragma once
#include <cstdint>
#include <deque>
#include <iterator>
#include <optional>
#include <set>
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
        // A trade that is older and not better than this one can never be the
        // answer again, so both queues stay sorted.
        while (!highs_.empty() && highs_.back().price <= price) highs_.pop_back();
        while (!lows_.empty() && lows_.back().price >= price) lows_.pop_back();
        highs_.push_back({time, price});
        lows_.push_back({time, price});
        if (lower_.empty() || price <= *lower_.rbegin()) lower_.insert(price);
        else upper_.insert(price);
        balance();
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

    std::optional<std::int64_t> high(Millis now) {
        expire(now);
        return highs_.empty() ? std::nullopt : std::optional(highs_.front().price);
    }

    std::optional<std::int64_t> low(Millis now) {
        expire(now);
        return lows_.empty() ? std::nullopt : std::optional(lows_.front().price);
    }

    std::optional<double> median(Millis now) {
        expire(now);
        if (lower_.empty()) return std::nullopt;
        const auto low_middle = static_cast<double>(*lower_.rbegin());
        if (lower_.size() > upper_.size()) return low_middle;
        return (low_middle + static_cast<double>(*upper_.begin())) / 2;
    }

private:
    struct Trade {
        Millis time;
        std::int64_t price;
        std::int64_t quantity;
    };
    struct Extreme {
        Millis time;
        std::int64_t price;
    };

    void expire(Millis now) {
        while (!trades_.empty() && trades_.front().time <= now - window_) {
            const Trade& t = trades_.front();
            volume_ -= t.quantity;
            value_ -= t.price * t.quantity;
            // Equal prices are interchangeable, so any copy may be removed.
            auto& half = t.price <= *lower_.rbegin() ? lower_ : upper_;
            half.erase(half.find(t.price));
            balance();
            trades_.pop_front();
        }
        while (!highs_.empty() && highs_.front().time <= now - window_) highs_.pop_front();
        while (!lows_.empty() && lows_.front().time <= now - window_) lows_.pop_front();
    }

    // lower_ holds the smaller half, and the extra price if the number is odd.
    void balance() {
        if (lower_.size() > upper_.size() + 1) {
            upper_.insert(lower_.extract(std::prev(lower_.end())));
        } else if (lower_.size() < upper_.size()) {
            lower_.insert(upper_.extract(upper_.begin()));
        }
    }

    Millis window_;
    std::deque<Trade> trades_;  // oldest first
    std::int64_t volume_ = 0;
    std::int64_t value_ = 0;    // sum of price * quantity, exact in integers
    std::deque<Extreme> highs_;  // falling prices, the front is the highest
    std::deque<Extreme> lows_;   // rising prices, the front is the lowest
    std::multiset<std::int64_t> lower_;
    std::multiset<std::int64_t> upper_;
};
