#include <cstdint>

#include "price_screen.h"
#include "test.h"

TEST(VersionsOfTheExample) {
    LatestValue<int> screen(10);
    std::uint64_t version = 0;
    int value = 0;
    CHECK(screen.load_if_new(version, value));
    CHECK_EQ(value, 10);
    CHECK_EQ(version, 1u);
    value = -1;
    CHECK(!screen.load_if_new(version, value));
    CHECK_EQ(value, -1);
    screen.store(20);
    screen.store(20);
    CHECK(screen.load_if_new(version, value));
    CHECK_EQ(value, 20);
    CHECK_EQ(version, 3u);
}
