#include <algorithm>
#include <optional>
#include <random>
#include <vector>

#include "rolling_stats.h"
#include "test.h"

TEST(SameAsLookingAtEveryTrade) {
    struct T {
        Millis time;
        std::int64_t price, quantity;
    };
    std::mt19937 rng(4);
    for (int round = 0; round < 20; ++round) {
        const Millis window = 1 + static_cast<Millis>(rng() % 50);
        RollingStats s(window);
        std::vector<T> all;
        Millis now = 0;
        for (int i = 0; i < 500; ++i) {
            now += static_cast<Millis>(rng() % 6);
            if (rng() % 3 != 0) {
                all.push_back({now, static_cast<std::int64_t>(rng() % 30), 1 + static_cast<std::int64_t>(rng() % 5)});
                s.on_trade(all.back().time, all.back().price, all.back().quantity);
            }
            std::optional<std::int64_t> high, low;
            std::int64_t volume = 0;
            for (const T& t : all) {
                if (t.time <= now - window) continue;
                high = high ? std::max(*high, t.price) : t.price;
                low = low ? std::min(*low, t.price) : t.price;
                volume += t.quantity;
            }
            CHECK_EQ(s.high(now), high);
            CHECK_EQ(s.low(now), low);
            CHECK_EQ(s.volume(now), volume);
        }
    }
}

TEST(FallingAndRisingPricesStayFast) {
    RollingStats s(1'000'000'000);
    for (Millis t = 0; t < 200'000; ++t) {
        s.on_trade(t, 1'000'000 - t, 1);
        CHECK_EQ(s.high(t), 1'000'000);
        CHECK_EQ(s.low(t), 1'000'000 - t);
    }
}
