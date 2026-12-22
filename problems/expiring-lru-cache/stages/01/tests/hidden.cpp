#include <list>
#include <random>
#include <utility>

#include "cache.h"
#include "test.h"

TEST(CapacityZeroAndOne) {
    Cache<int, int> none(0);
    none.put(1, 1);
    CHECK_EQ(none.get(1), std::nullopt);
    CHECK_EQ(none.size(), 0u);
    Cache<int, int> one(1);
    one.put(1, 1);
    one.put(1, 2);
    CHECK_EQ(one.get(1), 2);
    one.put(2, 3);
    CHECK_EQ(one.get(1), std::nullopt);
}

TEST(SameAsASimpleList) {
    std::mt19937 rng(2);
    Cache<int, int> c(8);
    std::list<std::pair<int, int>> slow;  // most recently used first
    for (int i = 0; i < 50'000; ++i) {
        const int key = static_cast<int>(rng() % 20);
        auto it = slow.begin();
        while (it != slow.end() && it->first != key) ++it;
        if (rng() % 2) {
            c.put(key, i);
            if (it != slow.end()) slow.erase(it);
            slow.emplace_front(key, i);
            if (slow.size() > 8) slow.pop_back();
        } else {
            const auto got = c.get(key);
            CHECK_EQ(got.has_value(), it != slow.end());
            if (it == slow.end()) continue;
            CHECK_EQ(*got, it->second);
            slow.splice(slow.begin(), slow, it);
        }
        CHECK_EQ(c.size(), slow.size());
    }
}
