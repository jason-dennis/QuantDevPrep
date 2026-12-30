#include <string>

#include "store.h"
#include "test.h"

TEST(Example) {
    Store s;
    s.set("a", "1", 10);
    s.begin();
    s.set("a", "2", 10);
    s.begin();
    s.set("a", "3", 20);
    CHECK(s.commit());
    CHECK_EQ(s.get("a", 20).value(), std::string("3"));
    CHECK(s.rollback());
    CHECK_EQ(s.get("a", 20).value(), std::string("1"));
    CHECK(!s.rollback());
    CHECK(!s.commit());
}

TEST(Forget) {
    Store s;
    for (const int t : {10, 20, 30}) s.set("a", std::to_string(t), t);
    s.forget(25);
    CHECK_EQ(s.history("a").size(), 2u);
    CHECK_EQ(s.get("a", 25).value(), std::string("20"));
}
