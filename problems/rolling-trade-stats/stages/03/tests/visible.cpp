#include "rolling_stats.h"
#include "test.h"

TEST(MiddlePrice) {
    RollingStats s(100);
    s.on_trade(0, 10, 1);
    CHECK_EQ(s.median(0), 10.0);
    s.on_trade(1, 1000, 500);
    CHECK_EQ(s.median(1), 505.0);
    s.on_trade(2, 11, 1);
    CHECK_EQ(s.median(2), 11.0);
    CHECK_EQ(s.median(100), 505.5);
    CHECK_EQ(s.median(102), std::nullopt);
}
