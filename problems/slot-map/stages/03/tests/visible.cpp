#include <vector>

#include "slot_map.h"
#include "test.h"

TEST(HandleIsSmall) {
    CHECK_EQ(sizeof(Handle), 4u);
    SlotMap<int> m;
    const Handle a = m.insert(1);
    const Handle b = m.insert(2);
    CHECK(a == a);
    CHECK(!(a == b));
    CHECK(m.get(Handle{}) == nullptr);
}

TEST(OldHandlesNeverComeBack) {
    SlotMap<int> m;
    std::vector<Handle> old;
    for (int i = 0; i < 2000; ++i) {
        const Handle h = m.insert(i);
        for (const Handle& o : old) CHECK(m.get(o) == nullptr);
        CHECK_EQ(*m.get(h), i);
        CHECK(m.erase(h));
        old.push_back(h);
    }
    CHECK_EQ(m.size(), 0u);
}
