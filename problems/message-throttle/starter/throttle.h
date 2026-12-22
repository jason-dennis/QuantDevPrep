#pragma once
#include <cstddef>
#include <cstdint>

using Nanos = std::int64_t;

class Throttle {
public:
    Throttle(std::size_t limit, Nanos window) {
        (void)limit;
        (void)window;
    }

    bool allow(Nanos now) {
        (void)now;
        return false;
    }
};
