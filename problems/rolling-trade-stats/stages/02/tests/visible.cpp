#include "rolling_stats.h"
#include "test.h"

TEST(TheNextBestTakesOver) {
    RollingStats s(100);
    s.on_trade(0, 50, 1);
    s.on_trade(10, 70, 1);
    s.on_trade(20, 60, 1);
    s.on_trade(30, 40, 1);
    CHECK_EQ(s.high(50), 70);
    CHECK_EQ(s.low(50), 40);
    CHECK_EQ(s.high(110), 60);
    CHECK_EQ(s.high(120), 40);
    CHECK_EQ(s.high(130), std::nullopt);
    CHECK_EQ(s.low(130), std::nullopt);
}
