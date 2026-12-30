#include <memory>
#include <string>
#include <vector>

#include "bus.h"
#include "test.h"

TEST(RemoveYourself) {
    Bus bus;
    int id = 0, calls = 0;
    const auto big = std::make_shared<std::string>(100, 'x');
    id = bus.subscribe("t", [&, big](const std::string&) {
        CHECK(bus.unsubscribe(id));
        CHECK_EQ(big->size(), 100u);  // still alive
        ++calls;
    });
    bus.subscribe("t", [&](const std::string&) { ++calls; });
    CHECK_EQ(bus.publish("t", ""), 2);
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(calls, 3);
}

TEST(RemoveOthers) {
    Bus bus;
    int first = 0, second = 0;
    std::string seen;
    first = bus.subscribe("t", [&](const std::string&) {
        seen += "1";
        bus.unsubscribe(second);
    });
    second = bus.subscribe("t", [&](const std::string&) { seen += "2"; });
    bus.subscribe("t", [&](const std::string&) {
        seen += "3";
        bus.unsubscribe(first);
    });
    CHECK_EQ(bus.publish("t", ""), 2);
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(seen, std::string("133"));
}

TEST(NewOnesWait) {
    Bus bus;
    int calls = 0;
    bus.subscribe("t", [&](const std::string&) { bus.subscribe("t", [&](const std::string&) { ++calls; }); });
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(calls, 0);
    CHECK_EQ(bus.publish("t", ""), 2);
    CHECK_EQ(calls, 1);
}

TEST(PublishInside) {
    Bus bus;
    std::string seen;
    bus.subscribe("t", [&](const std::string& m) {
        seen += m;
        if (m == "a") bus.publish("t", "b");
    });
    bus.subscribe("t", [&](const std::string& m) { seen += m; });
    CHECK_EQ(bus.publish("t", "a"), 2);
    CHECK_EQ(seen, std::string("abba"));
}
