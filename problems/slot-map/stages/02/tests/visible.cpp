#include <algorithm>
#include <vector>

#include "slot_map.h"
#include "test.h"

TEST(ValuesHaveNoGaps) {
    SlotMap<int> m;
    const Handle a = m.insert(10);
    const Handle b = m.insert(20);
    const Handle c = m.insert(30);
    CHECK(m.erase(a));
    std::vector<int> all(m.values().begin(), m.values().end());
    std::sort(all.begin(), all.end());
    CHECK_EQ(all, (std::vector<int>{20, 30}));
    CHECK_EQ(*m.get(b), 20);
    CHECK_EQ(*m.get(c), 30);
}

TEST(ValuesCanBeChanged) {
    SlotMap<int> m;
    const Handle a = m.insert(1);
    m.insert(2);
    for (int& v : m.values()) v *= 10;
    CHECK_EQ(*m.get(a), 10);
}
