#include "sheet.h"
#include "test.h"

TEST(Example) {
    Sheet s;
    s.set_formula("index", {{0.5, "a"}, {0.5, "b"}});
    CHECK(!s.get("index").has_value());
    s.set_value("a", 10);
    CHECK(!s.get("index").has_value());
    s.set_value("b", 20);
    CHECK_EQ(s.get("index").value(), 15.0);
    s.set_value("a", 30);
    CHECK_EQ(s.get("index").value(), 25.0);
    CHECK(!s.get("c").has_value());
}
