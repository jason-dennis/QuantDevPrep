#pragma once
#include <cstddef>
#include <cstdint>

// A point in time, in whole seconds
using Seconds = std::int64_t;

class RecentEvents {
public:
    // An event happens at this moment.
    void record(Seconds now) { (void)now; }

    // The number of events in the last 300 seconds
    std::size_t count(Seconds now) const {
        (void)now;
        return 0;
    }
};
