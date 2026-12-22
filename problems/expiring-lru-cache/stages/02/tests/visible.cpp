#include <cstdint>
#include <string>

#include "cache.h"
#include "test.h"

TEST(EntriesExpire) {
    std::int64_t now = 0;
    Cache<std::string, int> c(3, [&] { return now; });
    c.put("a", 1, 100);
    c.put("b", 2);
    now = 99;
    CHECK_EQ(c.get("a"), 1);
    now = 100;
    CHECK_EQ(c.get("a"), std::nullopt);
    CHECK_EQ(c.size(), 1u);
    now = 1'000'000;
    CHECK_EQ(c.get("b"), 2);
}

TEST(ExpiredEntriesGoBeforeLiveOnes) {
    std::int64_t now = 0;
    Cache<std::string, int> c(2, [&] { return now; });
    c.put("old but alive", 1);
    c.put("used just now", 2, 10);
    c.get("used just now");
    now = 10;
    c.put("new", 3);
    CHECK_EQ(c.get("old but alive"), 1);
    CHECK_EQ(c.get("new"), 3);
}

TEST(NewValueNewLifetime) {
    std::int64_t now = 0;
    Cache<int, int> c(2, [&] { return now; });
    c.put(1, 10, 100);
    now = 50;
    c.put(1, 11, 100);
    now = 120;
    CHECK_EQ(c.get(1), 11);
    c.put(1, 12);
    now = 10'000;
    CHECK_EQ(c.get(1), 12);
}
