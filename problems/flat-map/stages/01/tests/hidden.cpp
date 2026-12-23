#include <cstdint>
#include <random>
#include <unordered_map>

#include "flat_map.h"
#include "test.h"

namespace {
struct AlwaysTheSame {
    std::uint64_t operator()(std::uint64_t) const { return 0; }
};
struct AllAtTheEnd {
    std::uint64_t operator()(std::uint64_t) const { return UINT64_MAX; }
};

template <class Hash>
void compare(std::size_t max_entries, std::uint64_t keys, int steps) {
    std::mt19937_64 random(max_entries);
    FlatMap<Hash> map(max_entries);
    std::unordered_map<std::uint64_t, std::uint32_t> expected;
    for (int i = 0; i < steps; ++i) {
        const std::uint64_t key = random() % keys;
        const auto value = static_cast<std::uint32_t>(random());
        const auto it = expected.find(key);
        const std::uint32_t* found = map.find(key);
        CHECK_EQ(found != nullptr, it != expected.end());
        if (found) CHECK_EQ(*found, it->second);
        const bool possible = it == expected.end() && expected.size() < max_entries;
        CHECK_EQ(map.insert(key, value), possible);
        if (possible) expected.emplace(key, value);
        CHECK_EQ(map.size(), expected.size());
    }
}
}  // namespace

TEST(CompareWithUnorderedMap) {
    for (const std::size_t entries : {0u, 1u, 2u, 3u, 7u, 8u, 9u, 1000u}) compare<MixHash>(entries, 2'000, 5'000);
}

TEST(BadHashes) {
    compare<AlwaysTheSame>(50, 80, 1'000);
    compare<AllAtTheEnd>(50, 80, 1'000);
}

TEST(FullMapIsFast) {
    constexpr std::uint64_t kEntries = 1 << 17;
    FlatMap<> map(kEntries);
    for (std::uint64_t i = 0; i < kEntries; ++i) CHECK(map.insert(i, 1));
    std::size_t found = 0;
    for (std::uint64_t i = 0; i < 1'000'000; ++i) found += map.find(i) != nullptr;
    CHECK_EQ(found, kEntries);
}
