#include <cstdint>
#include <string>

#include "cache.h"
#include "test.h"

TEST(OldValueOfTheKeyDoesNotCount) {
    Cache<int, std::string> c(6, [] { return std::int64_t{0}; },
                              [](const int&, const std::string& v) { return v.size(); });
    c.put(1, "aaa");
    c.put(2, "bbb");
    c.put(1, "AAA");
    CHECK_EQ(c.size(), 2u);
    CHECK_EQ(c.get(2), "bbb");
    c.put(1, "");
    CHECK_EQ(c.weight(), 3u);
    CHECK_EQ(c.get(1), "");
}

TEST(ExpiredWeightIsFree) {
    std::int64_t now = 0;
    Cache<int, int> c(10, [&] { return now; },
                      [](const int&, const int& v) { return static_cast<std::size_t>(v); });
    c.put(1, 6, 50);
    c.put(2, 4);
    now = 50;
    CHECK_EQ(c.weight(), 4u);
    c.put(3, 6);
    CHECK_EQ(c.get(2), 4);
    CHECK_EQ(c.get(3), 6);
}

TEST(WeigherIsAskedOncePerPut) {
    int asked = 0;
    Cache<int, int> c(3, [] { return std::int64_t{0}; }, [&](const int&, const int&) {
        ++asked;
        return std::size_t{1};
    });
    for (int i = 0; i < 10; ++i) c.put(i, i);
    c.get(9);
    c.size();
    CHECK_EQ(asked, 10);
}

TEST(OlderConstructorsCountEntries) {
    Cache<int, std::string> c(2);
    c.put(1, "a long text that would never fit");
    c.put(2, "b");
    CHECK_EQ(c.weight(), 2u);
    c.put(3, "c");
    CHECK_EQ(c.size(), 2u);
}
