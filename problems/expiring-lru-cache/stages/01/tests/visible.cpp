#include <string>

#include "cache.h"
#include "test.h"

TEST(UnusedEntriesGoFirst) {
    Cache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    CHECK_EQ(c.get("a"), 1);
    c.put("c", 3);
    CHECK_EQ(c.get("b"), std::nullopt);
    CHECK_EQ(c.get("a"), 1);
    CHECK_EQ(c.get("c"), 3);
    CHECK_EQ(c.size(), 2u);
}

TEST(ReplacingAValue) {
    Cache<int, std::string> c(2);
    c.put(1, "x");
    c.put(2, "y");
    c.put(1, "z");
    CHECK_EQ(c.size(), 2u);
    c.put(3, "w");
    CHECK_EQ(c.get(1), "z");
    CHECK_EQ(c.get(2), std::nullopt);
}
