#include <algorithm>
#include <vector>

#include "slot_map.h"
#include "test.h"

TEST(AllHandlesAreDifferent) {
    SlotMap<int> m;
    const Handle stays = m.insert(-1);
    std::vector<Handle> seen;
    for (int i = 0; i < 1500; ++i) {
        const Handle h = m.insert(i);
        CHECK(std::find(seen.begin(), seen.end(), h) == seen.end());
        CHECK(!(h == stays));
        CHECK(!(h == Handle{}));
        seen.push_back(h);
        m.erase(h);
    }
    CHECK_EQ(*m.get(stays), -1);
    CHECK_EQ(m.values().size(), 1u);
}

TEST(RetiredSlotsCannotBeErasedTwice) {
    SlotMap<int> m;
    std::vector<Handle> old;
    for (int i = 0; i < 600; ++i) {
        old.push_back(m.insert(i));
        m.erase(old.back());
    }
    const Handle a = m.insert(1);
    const Handle b = m.insert(2);
    for (const Handle& o : old) CHECK(!m.erase(o));
    CHECK_EQ(*m.get(a), 1);
    CHECK_EQ(*m.get(b), 2);
}

TEST(ManyObjects) {
    SlotMap<int> m;
    std::vector<Handle> handles;
    for (int i = 0; i < 300'000; ++i) handles.push_back(m.insert(i));
    for (int i = 0; i < 300'000; i += 997) CHECK_EQ(*m.get(handles[static_cast<std::size_t>(i)]), i);
}
