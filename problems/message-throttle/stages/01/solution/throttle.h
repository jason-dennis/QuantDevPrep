#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using Nanos = std::int64_t;

class Throttle {
public:
    Throttle(std::size_t limit, Nanos window) : limit_(limit), window_(window) {
        if (limit == 0 || window <= 0) throw std::invalid_argument("Throttle");
    }

    bool allow(Nanos now) {
        if (sent_.size() < limit_) {
            sent_.push_back(now);
            return true;
        }
        // The message that was sent limit_ messages ago has to be out of the window.
        if (sent_[oldest_] > now - window_) return false;
        sent_[oldest_] = now;
        oldest_ = (oldest_ + 1) % limit_;
        return true;
    }

private:
    std::size_t limit_;
    Nanos window_;
    std::vector<Nanos> sent_;  // a ring with the times of the last limit_ messages
    std::size_t oldest_ = 0;
};
