#include <random>
#include <stdexcept>

#include "rolling_stats.h"
#include "test.h"

TEST(BadWindow) {
    int rejected = 0;
    for (const Millis w : {0, -5}) {
        try {
            RollingStats s(w);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    CHECK_EQ(rejected, 2);
}

TEST(ManyTradesAtOneTime) {
    RollingStats s(5);
    for (int i = 0; i < 4; ++i) s.on_trade(100, 10 + i, 1);
    CHECK_EQ(s.vwap(104), 11.5);
    CHECK_EQ(s.volume(105), 0);
    s.on_trade(105, 7, 2);
    CHECK_EQ(s.vwap(105), 7.0);
}

TEST(NoErrorAfterMillionsOfTrades) {
    RollingStats s(100);
    std::mt19937 rng(1);
    for (Millis t = 0; t < 1'000'000; ++t)
        s.on_trade(t, 1'000'000'007 + static_cast<std::int64_t>(rng() % 1000), 3);
    s.on_trade(2'000'000, 5, 1);
    CHECK_EQ(s.vwap(2'000'000), 5.0);
}

TEST(QuestionsDoNotScanTheWindow) {
    RollingStats s(1'000'000'000);
    for (Millis t = 0; t < 200'000; ++t) {
        s.on_trade(t, 100, 1);
        CHECK_EQ(s.vwap(t), 100.0);
    }
    CHECK_EQ(s.volume(200'000), 200'000);
}
