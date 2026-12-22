#include <algorithm>
#include <random>
#include <stdexcept>
#include <vector>

#include "test.h"
#include "throttle.h"

TEST(BadParameters) {
    int rejected = 0;
    const auto attempt = [&](std::size_t limit, Nanos window) {
        try {
            Throttle t(limit, window);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    };
    attempt(0, 10);
    attempt(1, 0);
    attempt(1, -1);
    attempt(1, 1);
    CHECK_EQ(rejected, 3);
}

TEST(SameAsCountingEveryMessage) {
    std::mt19937 rng(1);
    for (int round = 0; round < 50; ++round) {
        const std::size_t limit = 1 + rng() % 6;
        const Nanos window = 1 + static_cast<Nanos>(rng() % 40);
        Throttle t(limit, window);
        std::vector<Nanos> sent;
        Nanos now = static_cast<Nanos>(rng() % 100);
        for (int i = 0; i < 500; ++i) {
            now += static_cast<Nanos>(rng() % 8);
            const auto recent = std::count_if(sent.begin(), sent.end(),
                                              [&](Nanos s) { return s > now - window; });
            const bool expected = static_cast<std::size_t>(recent) < limit;
            CHECK_EQ(t.allow(now), expected);
            if (expected) sent.push_back(now);
        }
    }
}

TEST(LargeLimitStaysFast) {
    Throttle t(100'000, 1'000'000);
    Nanos allowed = 0;
    for (Nanos now = 0; now < 3'000'000; now += 2) allowed += t.allow(now) ? 1 : 0;
    CHECK_EQ(allowed, 300'000);
}
