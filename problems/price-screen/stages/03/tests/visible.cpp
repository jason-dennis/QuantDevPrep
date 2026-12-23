#include <cstdint>

#include "price_screen.h"
#include "test.h"

TEST(BroadcastExample) {
    Broadcast<int, 4> channel;
    channel.publish(1);
    Broadcast<int, 4>::Reader r(channel);
    int m = 0;
    CHECK(!r.read(m));
    channel.publish(2);
    channel.publish(3);
    CHECK(r.read(m));
    CHECK_EQ(m, 2);
    for (int i = 4; i <= 8; ++i) channel.publish(i);
    for (int expected = 5; expected <= 8; ++expected) {
        CHECK(r.read(m));
        CHECK_EQ(m, expected);
    }
    CHECK(!r.read(m));
    CHECK_EQ(m, 8);
    CHECK_EQ(r.lost(), 2u);
}
