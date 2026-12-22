#include "test.h"
#include "throttle.h"

TEST(RollingWindow) {
    Throttle t(2, 1000);
    CHECK(t.allow(0));
    CHECK(t.allow(900));
    CHECK(!t.allow(999));
    CHECK(t.allow(1000));
    CHECK(!t.allow(1500));
    CHECK(t.allow(1900));
}

TEST(NoBurstAtTheBorder) {
    Throttle t(100, 1000);
    for (int i = 0; i < 100; ++i) CHECK(t.allow(990));
    for (Nanos now = 1000; now < 1990; ++now) CHECK(!t.allow(now));
    CHECK(t.allow(1990));
}
