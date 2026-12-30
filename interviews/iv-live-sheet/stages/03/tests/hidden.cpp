#include <optional>
#include <string>

#include "sheet.h"
#include "test.h"

TEST(VeryLongChain) {
    int calls = 0;
    Sheet s([&](const std::string&, std::optional<double>) { ++calls; });
    constexpr int kCells = 100'000;
    for (int i = 1; i <= kCells; ++i) s.set_formula("c" + std::to_string(i), {{1, "c" + std::to_string(i - 1)}});
    s.set_value("c0", 3);
    CHECK_EQ(calls, kCells + 1);
    CHECK_EQ(s.get("c100000").value(), 3.0);
    CHECK(!s.set_formula("c0", {{1, "c100000"}}));
}

TEST(CyclesInAGroup) {
    Sheet s;
    s.begin();
    CHECK(s.set_formula("a", {{1, "b"}}));
    CHECK(s.set_formula("b", {{1, "c"}}));
    CHECK(!s.set_formula("c", {{1, "a"}}));
    s.set_value("c", 4);
    s.commit();
    CHECK_EQ(s.get("a").value(), 4.0);
}

TEST(SmallChangesAreFast) {
    int calls = 0;
    Sheet s([&](const std::string&, std::optional<double>) { ++calls; });
    s.begin();
    for (int i = 0; i < 50'000; ++i) {
        const std::string n = std::to_string(i);
        s.set_value("p" + n, i);
        s.set_formula("f" + n, {{2, "p" + n}});
    }
    s.commit();
    CHECK_EQ(calls, 100'000);
    for (int i = 0; i < 50'000; ++i) s.set_value("p" + std::to_string(i), -1);
    CHECK_EQ(calls, 200'000);
    CHECK_EQ(s.get("f49999").value(), -2.0);
}

TEST(FormulaChangesInAGroup) {
    int calls = 0;
    Sheet s([&](const std::string&, std::optional<double>) { ++calls; });
    s.set_value("a", 1);
    s.set_value("b", 2);
    s.set_formula("x", {{1, "a"}});
    s.set_formula("y", {{1, "x"}});
    calls = 0;
    s.begin();
    s.set_formula("x", {{1, "b"}});
    s.set_value("a", 100);
    s.commit();
    CHECK_EQ(calls, 3);
    CHECK_EQ(s.get("y").value(), 2.0);
    s.begin();
    s.commit();
    CHECK_EQ(calls, 3);
    s.set_value("a", 101);
    CHECK_EQ(calls, 4);
}
