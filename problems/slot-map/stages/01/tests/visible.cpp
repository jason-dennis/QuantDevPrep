#include <memory>
#include <string>

#include "slot_map.h"
#include "test.h"

TEST(InsertAndGet) {
    SlotMap<std::string> m;
    const Handle a = m.insert("one");
    const Handle b = m.insert("two");
    CHECK_EQ(m.size(), 2u);
    CHECK(m.get(a) != nullptr);
    CHECK_EQ(*m.get(a), "one");
    CHECK_EQ(*m.get(b), "two");
    *m.get(a) += "!";
    CHECK_EQ(*m.get(a), "one!");
}

TEST(OldHandlesAreInvalid) {
    SlotMap<std::string> m;
    const Handle a = m.insert("first");
    CHECK(m.erase(a));
    CHECK(m.get(a) == nullptr);
    CHECK(!m.erase(a));
    const Handle b = m.insert("second");
    CHECK(m.get(a) == nullptr);
    CHECK_EQ(*m.get(b), "second");
    CHECK_EQ(m.size(), 1u);
}

TEST(DefaultHandle) {
    SlotMap<int> m;
    CHECK(m.get(Handle{}) == nullptr);
    m.insert(1);
    CHECK(m.get(Handle{}) == nullptr);
    CHECK(!m.erase(Handle{}));
}
