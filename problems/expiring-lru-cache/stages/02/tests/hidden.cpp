#include <algorithm>
#include <cstdint>
#include <list>
#include <random>

#include "cache.h"
#include "test.h"

TEST(SameAsASimpleList) {
    struct E {
        int key, value;
        std::int64_t end;
    };
    std::mt19937 rng(3);
    std::int64_t now = 0;
    Cache<int, int> c(8, [&] { return now; });
    std::list<E> slow;  // most recently used first
    for (int i = 0; i < 50'000; ++i) {
        now += static_cast<std::int64_t>(rng() % 3);
        std::erase_if(slow, [&](const E& e) { return e.end <= now; });
        const int key = static_cast<int>(rng() % 20);
        const auto it = std::find_if(slow.begin(), slow.end(), [&](const E& e) { return e.key == key; });
        if (rng() % 2) {
            std::int64_t end = INT64_MAX;
            if (rng() % 3) {
                const std::int64_t ttl = 1 + static_cast<std::int64_t>(rng() % 30);
                c.put(key, i, ttl);
                end = now + ttl;
            } else {
                c.put(key, i);
            }
            if (it != slow.end()) slow.erase(it);
            slow.push_front({key, i, end});
            if (slow.size() > 8) slow.pop_back();
        } else {
            const auto got = c.get(key);
            CHECK_EQ(got.has_value(), it != slow.end());
            if (it == slow.end()) continue;
            CHECK_EQ(*got, it->value);
            slow.splice(slow.begin(), slow, it);
        }
        CHECK_EQ(c.size(), slow.size());
    }
}

TEST(ManyEntriesWithDifferentLifetimes) {
    std::int64_t now = 0;
    Cache<int, int> c(100'000, [&] { return now; });
    for (int i = 0; i < 100'000; ++i) c.put(i, i, 100'000 + i);
    for (int i = 0; i < 100'000; ++i) {
        now = 100'000 + i;
        CHECK_EQ(c.get(i), std::nullopt);
        c.put(200'000 + i, i);
        CHECK_EQ(c.size(), 100'000u);
    }
}
