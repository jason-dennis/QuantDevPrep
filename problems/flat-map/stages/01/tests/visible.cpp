#include <cstdint>

#include "flat_map.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    FlatMap<> map(2);
    CHECK(map.insert(500, 7));
    CHECK(!map.insert(500, 8));
    CHECK_EQ(*map.find(500), 7u);
    CHECK(map.find(501) == nullptr);
    CHECK(map.insert(0, 1));
    CHECK(!map.insert(3, 1));
    CHECK_EQ(map.size(), 2u);
    *map.find(0) = 9;
    CHECK_EQ(*map.find(0), 9u);
}

TEST(SpecialKeys) {
    FlatMap<> map(3);
    CHECK(map.find(0) == nullptr);
    CHECK(map.find(UINT64_MAX) == nullptr);
    CHECK(map.insert(UINT64_MAX, 1));
    CHECK(map.insert(0, 2));
    CHECK_EQ(*map.find(UINT64_MAX), 1u);
    CHECK_EQ(*map.find(0), 2u);
}
