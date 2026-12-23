#include <cstdint>
#include <random>
#include <unordered_map>

#include "flat_map.h"
#include "test.h"

namespace {
template <int kCells>
struct FewCells {
    std::uint64_t operator()(std::uint64_t key) const { return (key % kCells) * 5 - 3; }
};

template <class Hash>
void compare(std::size_t max_entries, std::uint64_t keys, int steps) {
    std::mt19937_64 random(max_entries);
    FlatMap<Hash> map(max_entries);
    std::unordered_map<std::uint64_t, std::uint32_t> expected;
    for (int i = 0; i < steps; ++i) {
        const std::uint64_t key = random() % keys;
        if (random() % 2) {
            const auto value = static_cast<std::uint32_t>(random());
            const bool possible = !expected.contains(key) && expected.size() < max_entries;
            CHECK_EQ(map.insert(key, value), possible);
            if (possible) expected.emplace(key, value);
        } else {
            CHECK_EQ(map.erase(key), expected.erase(key) == 1);
        }
        CHECK_EQ(map.size(), expected.size());
        if (i % 8 != 0) continue;
        for (std::uint64_t k = 0; k < keys; ++k) {
            const auto it = expected.find(k);
            const std::uint32_t* found = map.find(k);
            CHECK_EQ(found != nullptr, it != expected.end());
            if (found) CHECK_EQ(*found, it->second);
        }
    }
}
}  // namespace

TEST(CompareSmallMaps) {
    for (const std::size_t entries : {1u, 2u, 3u, 5u, 8u, 13u, 20u}) {
        compare<MixHash>(entries, 40, 4'000);
        compare<FewCells<1>>(entries, 40, 4'000);
        compare<FewCells<3>>(entries, 40, 4'000);
        compare<FewCells<9>>(entries, 40, 4'000);
    }
}

TEST(FullMapWithManyChanges) {
    constexpr std::uint64_t kEntries = 1 << 15;
    std::mt19937_64 random(5);
    FlatMap<> map(kEntries);
    std::vector<std::uint64_t> keys;
    for (std::uint64_t i = 0; i < kEntries; ++i) {
        keys.push_back(random());
        CHECK(map.insert(keys.back(), 1));
    }
    for (int i = 0; i < 1'000'000; ++i) {
        std::uint64_t& key = keys[random() % kEntries];
        CHECK(map.erase(key));
        key = random();
        CHECK(map.insert(key, 1));
    }
    CHECK_EQ(map.size(), kEntries);
}
