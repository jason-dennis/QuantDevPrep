#include <algorithm>
#include <cstdint>

#include "flat_map.h"
#include "test.h"

namespace {
std::uint64_t calls = 0;

struct CountingHash {
    std::uint64_t operator()(std::uint64_t key) const {
        ++calls;
        return MixHash{}(key);
    }
};
}  // namespace

TEST(NoInsertTakesLong) {
    FlatMap<CountingHash> map;
    std::uint64_t most = 0;
    for (std::uint64_t i = 0; i < 1'000'000; ++i) {
        const std::uint64_t before = calls;
        CHECK(map.insert(i, static_cast<std::uint32_t>(i)));
        most = std::max(most, calls - before);
    }
    CHECK(most <= 500);
    CHECK_EQ(map.size(), 1'000'000u);
    for (std::uint64_t i = 0; i < 1'000'000; i += 7) CHECK_EQ(*map.find(i), i);
    CHECK(!map.insert(77, 1));
}
