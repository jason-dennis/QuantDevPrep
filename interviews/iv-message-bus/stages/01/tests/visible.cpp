#include <string>
#include <vector>

#include "bus.h"
#include "test.h"

TEST(Example) {
    Bus bus;
    std::vector<std::string> seen;
    const int a = bus.subscribe("prices", [&](const std::string& m) { seen.push_back("a" + m); });
    const int b = bus.subscribe("prices", [&](const std::string& m) { seen.push_back("b" + m); });
    CHECK(a != b);
    CHECK_EQ(bus.publish("prices", "10"), 2);
    CHECK_EQ(bus.publish("news", "hello"), 0);
    CHECK(bus.unsubscribe(a));
    CHECK(!bus.unsubscribe(a));
    CHECK_EQ(bus.publish("prices", "11"), 1);
    CHECK_EQ(seen, (std::vector<std::string>{"a10", "b10", "b11"}));
}
