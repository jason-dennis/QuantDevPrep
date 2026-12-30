#include <string>
#include <vector>

#include "store.h"
#include "test.h"

TEST(GroupsInsideEachOther) {
    Store s;
    s.begin();
    s.set("a", "1", 1);
    s.begin();
    s.set("a", "2", 1);
    s.erase("a", 2);
    s.set("b", "1", 1);
    CHECK(s.rollback());
    CHECK_EQ(s.get("a", 5).value(), std::string("1"));
    CHECK(s.history("b").empty());
    CHECK_EQ(s.keys("", 5), (std::vector<std::string>{"a"}));
    CHECK(s.commit());
    CHECK(!s.rollback());
    CHECK_EQ(s.get("a", 5).value(), std::string("1"));
}

TEST(TheSameChangeManyTimes) {
    Store s;
    s.erase("a", 1);
    s.begin();
    for (int i = 0; i < 5; ++i) s.set("a", std::to_string(i), 1);
    s.begin();
    s.set("a", "x", 1);
    CHECK(s.commit());
    CHECK(s.rollback());
    CHECK_EQ(s.history("a").size(), 1u);
    CHECK(!s.history("a")[0].second.has_value());
}

TEST(AfterARollbackTheKeyIsGone) {
    Store s;
    s.begin();
    s.erase("ghost", 1);
    CHECK_EQ(s.history("ghost").size(), 1u);
    s.rollback();
    CHECK(s.history("ghost").empty());
}

TEST(ForgetErased) {
    Store s;
    s.set("a", "1", 10);
    s.erase("a", 20);
    s.set("b", "1", 10);
    s.erase("b", 20);
    s.set("b", "2", 30);
    s.set("c", "1", 50);
    s.erase("d", 25);
    s.erase("e", 26);
    s.forget(25);
    CHECK(s.history("a").empty());
    CHECK_EQ(s.history("b").size(), 1u);
    CHECK(!s.get("b", 29).has_value());
    CHECK_EQ(s.get("b", 30).value(), std::string("2"));
    CHECK_EQ(s.history("c").size(), 1u);
    CHECK(s.history("d").empty());
    CHECK_EQ(s.history("e").size(), 1u);
    s.forget(50);
    CHECK_EQ(s.history("c").size(), 1u);
    CHECK_EQ(s.history("b").size(), 1u);
    CHECK(s.history("e").empty());
}

TEST(SmallGroupsInALargeStore) {
    Store s;
    for (int i = 0; i < 50'000; ++i) s.set(std::to_string(i), "v", 0);
    for (int i = 0; i < 50'000; ++i) {
        s.begin();
        s.set("5", "w", 0);
        s.rollback();
    }
    CHECK_EQ(s.get("5", 0).value(), std::string("v"));
}
