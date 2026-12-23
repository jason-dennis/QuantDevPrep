#include <cstdint>

#include "flat_map.h"
#include "test.h"

namespace {
struct Itself {
    std::uint64_t operator()(std::uint64_t key) const { return key % 100; }
};
}  // namespace

TEST(EraseTheExample) {
    FlatMap<Itself> map(10);
    map.insert(3, 1);
    map.insert(103, 2);
    map.insert(5, 3);
    map.insert(4, 4);
    CHECK(map.erase(3));
    CHECK(!map.erase(3));
    CHECK(map.find(3) == nullptr);
    CHECK_EQ(*map.find(103), 2u);
    CHECK_EQ(*map.find(5), 3u);
    CHECK_EQ(*map.find(4), 4u);
    CHECK_EQ(map.size(), 3u);
}

TEST(AlwaysNewKeys) {
    constexpr std::uint64_t kEntries = 60'000;
    FlatMap<> map(kEntries);
    for (std::uint64_t i = 0; i < 1'000'000; ++i) {
        CHECK(map.insert(i, 0));
        if (i >= 1'000) CHECK(map.erase(i - 1'000));
        CHECK(map.find(i + 5'000'000) == nullptr);
    }
}
