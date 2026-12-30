#include <string>

#include "sheet.h"
#include "test.h"

TEST(FormulasOfFormulas) {
    Sheet s;
    s.set_formula("spread", {{1, "index"}, {-1, "future"}});
    s.set_formula("index", {{2, "a"}, {3, "a"}});
    s.set_value("a", 4);
    s.set_value("future", 19);
    CHECK_EQ(s.get("spread").value(), 1.0);
}

TEST(ReplaceEverything) {
    Sheet s;
    s.set_value("a", 1);
    s.set_formula("b", {{2, "a"}});
    s.set_formula("c", {{10, "b"}});
    CHECK_EQ(s.get("c").value(), 20.0);
    s.set_value("b", 5);
    CHECK_EQ(s.get("c").value(), 50.0);
    s.set_value("a", 100);
    CHECK_EQ(s.get("c").value(), 50.0);
    s.set_formula("b", {{1, "missing"}});
    CHECK(!s.get("c").has_value());
    s.set_value("missing", 0);
    CHECK_EQ(s.get("c").value(), 0.0);
}

TEST(ManyWaysToTheSameCell) {
    Sheet s;
    s.set_value("c0", 1);
    for (int i = 1; i <= 50; ++i) {
        const std::string before = "c" + std::to_string(i - 1);
        s.set_formula("c" + std::to_string(i), {{0.5, before}, {0.5, before}});
    }
    CHECK_EQ(s.get("c50").value(), 1.0);
}
