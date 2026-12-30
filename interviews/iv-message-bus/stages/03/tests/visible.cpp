#include <string>
#include <type_traits>
#include <utility>

#include "bus.h"
#include "test.h"

TEST(Example) {
    Bus bus;
    int calls = 0;
    {
        const Subscription s = bus.listen("prices", [&](const std::string&) { ++calls; });
        CHECK(s ? true : false);
        CHECK_EQ(bus.publish("prices", "10"), 1);
    }
    CHECK_EQ(bus.publish("prices", "11"), 0);
    CHECK_EQ(calls, 1);
}

TEST(OnlyMove) {
    CHECK(!std::is_copy_constructible_v<Subscription>);
    CHECK(!std::is_copy_assignable_v<Subscription>);
    CHECK(std::is_nothrow_move_constructible_v<Subscription>);
    CHECK(!Subscription());
}
