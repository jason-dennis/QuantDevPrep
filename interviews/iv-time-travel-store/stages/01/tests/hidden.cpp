#include <string>

#include "store.h"
#include "test.h"

TEST(TheSameTime) {
    Store s;
    s.set("a", "1", 5);
    s.set("a", "2", 5);
    CHECK_EQ(s.get("a", 5).value(), std::string("2"));
    s.erase("a", 5);
    CHECK(!s.get("a", 5).has_value());
    s.set("a", "", 5);
    CHECK_EQ(s.get("a", 1'000'000'000'000).value(), std::string(""));
}

TEST(EraseAndSetAgain) {
    Store s;
    s.erase("a", -10);
    s.set("a", "x", -5);
    s.erase("a", 0);
    s.set("a", "y", 7);
    CHECK(!s.get("a", -6).has_value());
    CHECK_EQ(s.get("a", -1).value(), std::string("x"));
    CHECK(!s.get("a", 6).has_value());
    CHECK_EQ(s.get("a", 7).value(), std::string("y"));
}

TEST(ManyChanges) {
    Store s;
    for (int i = 0; i < 100'000; ++i) s.set("a", std::to_string(i), 2 * i);
    bool good = true;
    for (int i = 0; i < 100'000; ++i) good = good && s.get("a", 2 * i + 1) == std::to_string(i);
    CHECK(good);
}
