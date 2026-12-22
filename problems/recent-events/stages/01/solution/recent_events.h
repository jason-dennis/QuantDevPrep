#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

using Seconds = std::int64_t;

class RecentEvents {
public:
    void record(Seconds now) { ++second(now).count; }

    std::size_t count(Seconds now) const {
        std::size_t sum = 0;
        for (const Second& s : seconds_)
            if (s.time > now - kWindow && s.time <= now) sum += s.count;
        return sum;
    }

private:
    static constexpr Seconds kWindow = 300;

    struct Second {
        Seconds time = -1;
        std::size_t count = 0;
    };

    static std::size_t slot(Seconds time) { return static_cast<std::size_t>(time % kWindow); }

    // The entry for this second. An older one in the same place is out of date.
    Second& second(Seconds time) {
        Second& s = seconds_[slot(time)];
        if (s.time != time) {
            s = Second{};
            s.time = time;
        }
        return s;
    }

    std::array<Second, static_cast<std::size_t>(kWindow)> seconds_{};
};
