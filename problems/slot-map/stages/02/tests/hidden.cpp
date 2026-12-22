#include <algorithm>
#include <iterator>
#include <map>
#include <random>
#include <vector>

#include "slot_map.h"
#include "test.h"

TEST(EraseTheLastOne) {
    SlotMap<int> m;
    const Handle a = m.insert(1);
    const Handle b = m.insert(2);
    CHECK(m.erase(b));
    CHECK_EQ(*m.get(a), 1);
    CHECK(m.erase(a));
    CHECK(m.values().empty());
}

TEST(ReserveKeepsObjectsInPlace) {
    SlotMap<int> m;
    m.reserve(1000);
    m.insert(0);
    const int* first = m.values().data();
    for (int i = 1; i < 1000; ++i) m.insert(i);
    CHECK(m.values().data() == first);
}

TEST(HandlesSurviveEveryErase) {
    std::mt19937 rng(8);
    SlotMap<int> m;
    std::map<int, Handle> live;
    for (int i = 0; i < 5000; ++i) {
        if (live.empty() || rng() % 2 == 0) {
            live[i] = m.insert(i);
        } else {
            const auto it = std::next(live.begin(), static_cast<long>(rng() % live.size()));
            CHECK(m.erase(it->second));
            live.erase(it);
        }
        if (i % 50 != 0) continue;
        std::vector<int> all(m.values().begin(), m.values().end());
        std::sort(all.begin(), all.end());
        std::vector<int> expected;
        for (const auto& [value, handle] : live) {
            expected.push_back(value);
            CHECK_EQ(*m.get(handle), value);
        }
        CHECK_EQ(all, expected);
    }
}
