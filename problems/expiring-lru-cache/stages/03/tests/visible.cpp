#include <cstdint>
#include <string>

#include "cache.h"
#include "test.h"

static Cache<int, std::string> by_length(std::size_t capacity) {
    return {capacity, [] { return std::int64_t{0}; },
            [](const int&, const std::string& v) { return v.size(); }};
}

TEST(HeavyEntryRemovesSeveral) {
    auto c = by_length(10);
    c.put(1, "aaa");
    c.put(2, "bbb");
    c.put(3, "ccc");
    CHECK_EQ(c.weight(), 9u);
    c.put(4, "dddddd");
    CHECK_EQ(c.get(1), std::nullopt);
    CHECK_EQ(c.get(2), std::nullopt);
    CHECK_EQ(c.get(3), "ccc");
    CHECK_EQ(c.weight(), 9u);
}

TEST(TooHeavyForTheCache) {
    auto c = by_length(5);
    c.put(1, "aa");
    c.put(2, "bb");
    c.put(3, "cccccc");
    CHECK_EQ(c.size(), 2u);
    c.put(1, "cccccc");
    CHECK_EQ(c.get(1), std::nullopt);
    CHECK_EQ(c.get(2), "bb");
    CHECK_EQ(c.weight(), 2u);
}
