#include <algorithm>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "rolling_stats.h"
#include "test.h"

TEST(SameAsSorting) {
    std::mt19937 rng(9);
    for (int round = 0; round < 20; ++round) {
        const Millis window = 1 + static_cast<Millis>(rng() % 60);
        RollingStats s(window);
        std::vector<std::pair<Millis, std::int64_t>> all;
        Millis now = 0;
        for (int i = 0; i < 400; ++i) {
            now += static_cast<Millis>(rng() % 5);
            if (rng() % 4 != 0) {
                all.emplace_back(now, static_cast<std::int64_t>(rng() % 12) - 5);
                s.on_trade(now, all.back().second, 1);
            }
            std::vector<double> in;
            for (const auto& [time, price] : all)
                if (time > now - window) in.push_back(static_cast<double>(price));
            std::sort(in.begin(), in.end());
            std::optional<double> expected;
            if (!in.empty()) expected = (in[(in.size() - 1) / 2] + in[in.size() / 2]) / 2;
            CHECK_EQ(s.median(now), expected);
        }
    }
}

TEST(LargeWindow) {
    RollingStats s(50'000);
    std::mt19937 rng(10);
    for (Millis t = 0; t < 100'000; ++t) {
        s.on_trade(t, static_cast<std::int64_t>(rng() % 1000), 1);
        CHECK(s.median(t).has_value());
    }
    const double m = *s.median(100'000);
    CHECK(m > 450 && m < 550);
}
