#pragma once
#include <cstddef>
#include <cstdint>

using Nanos = std::int64_t;  // a time or a length of time, in nanoseconds

class Throttle {
public:
    // At most `limit` messages in any time span of length `window`.
    Throttle(std::size_t limit, Nanos window) {
        (void)limit;
        (void)window;
    }

    // May one message be sent at the time `now`? If so, it counts as sent.
    bool allow(Nanos now) {
        (void)now;
        return false;
    }
};
