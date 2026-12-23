#include <algorithm>
#include <cstdint>
#include <random>
#include <unordered_map>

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
struct FewCells {
    std::uint64_t operator()(std::uint64_t key) const { return key % 7 * 11 - 4; }
};
}  // namespace

TEST(EmptyMap) {
    FlatMap<> map;
    CHECK(map.find(0) == nullptr);
    CHECK(!map.erase(0));
    CHECK_EQ(map.size(), 0u);
}

TEST(CompareWhileGrowing) {
    for (unsigned seed = 0; seed < 40; ++seed) {
        std::mt19937_64 random(seed);
        FlatMap<> good;
        FlatMap<FewCells> bad;
        std::unordered_map<std::uint64_t, std::uint32_t> expected;
        for (int i = 0; i < 700; ++i) {
            const std::uint64_t key = random() % 300;
            // First more new entries, later more removed ones
            if (random() % 700 > static_cast<unsigned>(i) / 2) {
                const auto value = static_cast<std::uint32_t>(i);
                const bool is_new = expected.emplace(key, value).second;
                CHECK_EQ(good.insert(key, value), is_new);
                CHECK_EQ(bad.insert(key, value), is_new);
            } else {
                const bool removed = expected.erase(key) == 1;
                CHECK_EQ(good.erase(key), removed);
                CHECK_EQ(bad.erase(key), removed);
            }
            CHECK_EQ(good.size(), expected.size());
            CHECK_EQ(bad.size(), expected.size());
            for (std::uint64_t k = random() % 10; k < 300; k += 10) {
                const auto it = expected.find(k);
                const std::uint32_t* a = good.find(k);
                const std::uint32_t* b = bad.find(k);
                CHECK_EQ(a != nullptr, it != expected.end());
                CHECK_EQ(b != nullptr, it != expected.end());
                if (a) CHECK(*a == it->second && *b == it->second);
            }
        }
    }
}

TEST(NoCallTakesLong) {
    std::mt19937_64 random(3);
    FlatMap<CountingHash> map;
    std::vector<std::uint64_t> keys;
    std::uint64_t most = 0;
    const auto measure = [&](auto&& function) {
        const std::uint64_t before = calls;
        CHECK(function());
        most = std::max(most, calls - before);
    };
    for (int i = 0; i < 1'200'000; ++i) {
        if (keys.empty() || random() % 3 != 0) {
            keys.push_back(random());
            measure([&] { return map.insert(keys.back(), 1); });
        } else {
            std::swap(keys[random() % keys.size()], keys.back());
            measure([&] { return map.find(keys.back()) != nullptr; });
            measure([&] { return map.erase(keys.back()); });
            keys.pop_back();
        }
    }
    CHECK(most <= 500);
    CHECK_EQ(map.size(), keys.size());
    for (const std::uint64_t key : keys) CHECK(map.find(key) != nullptr);
}

TEST(ManyChangesInASmallMap) {
    FlatMap<> map;
    for (std::uint64_t i = 0; i < 2'000'000; ++i) {
        map.insert(i, 0);
        if (i >= 100) CHECK(map.erase(i - 100));
    }
    CHECK_EQ(map.size(), 100u);
}
