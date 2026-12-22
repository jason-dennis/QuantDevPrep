#include "rolling_stats.h"
#include "test.h"

TEST(TradesLeaveTheWindow) {
    RollingStats s(1000);
    s.on_trade(0, 100, 10);
    s.on_trade(500, 110, 30);
    CHECK_EQ(s.vwap(999), 107.5);
    CHECK_EQ(s.volume(999), 40);
    CHECK_EQ(s.vwap(1000), 110.0);
    CHECK_EQ(s.vwap(1500), std::nullopt);
    CHECK_EQ(s.volume(1500), 0);
}

TEST(NoTradesNoPrice) {
    RollingStats s(10);
    CHECK(!s.vwap(0).has_value());
    CHECK_EQ(s.volume(5), 0);
}
