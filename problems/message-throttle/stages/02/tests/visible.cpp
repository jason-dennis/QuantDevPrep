#include "test.h"
#include "throttle.h"

TEST(BothLimitsCount) {
    SessionThrottle t({3, 1000}, {2, 1000});
    CHECK(t.allow(1, 0));
    CHECK(t.allow(1, 0));
    CHECK(!t.allow(1, 0));  // client 1 is at its limit
    CHECK(t.allow(2, 0));
    CHECK(!t.allow(2, 0));  // the session is full
    CHECK(t.allow(2, 1000));
}

TEST(RejectedMessagesUseNothing) {
    SessionThrottle t({3, 1000}, {1, 1000});
    CHECK(t.allow(1, 0));
    for (int i = 0; i < 10; ++i) CHECK(!t.allow(1, 1));
    CHECK(t.allow(2, 2));  // the session still has two places
    CHECK(t.allow(3, 3));
    for (int i = 0; i < 10; ++i) CHECK(!t.allow(4, 4));
    CHECK(t.allow(4, 1000));  // client 4 has not used its place
}
