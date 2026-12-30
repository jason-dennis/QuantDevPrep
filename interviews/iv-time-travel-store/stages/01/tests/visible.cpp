#include "store.h"
#include "test.h"

TEST(Example) {
    Store s;
    s.set("limit", "10", 100);
    s.set("limit", "20", 200);
    s.erase("limit", 300);
    CHECK(!s.get("limit", 99).has_value());
    CHECK_EQ(s.get("limit", 100).value(), std::string("10"));
    CHECK_EQ(s.get("limit", 250).value(), std::string("20"));
    CHECK(!s.get("limit", 300).has_value());
    CHECK(!s.get("other", 100).has_value());
}
