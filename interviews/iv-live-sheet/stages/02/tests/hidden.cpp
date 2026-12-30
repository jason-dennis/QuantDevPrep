#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "sheet.h"
#include "test.h"

TEST(OnlyRealChanges) {
    int calls = 0;
    Sheet s([&](const std::string&, std::optional<double>) { ++calls; });
    s.set_value("a", 1);
    s.set_value("a", 1);
    CHECK_EQ(calls, 1);
    s.set_formula("zero", {{1, "a"}, {-1, "a"}});
    CHECK_EQ(calls, 2);
    s.set_value("a", 5);
    CHECK_EQ(calls, 3);
    s.set_formula("nothing", {{1, "unknown"}});
    CHECK_EQ(calls, 3);
}

TEST(AValueDisappears) {
    std::vector<std::string> news;
    Sheet s([&](const std::string& cell, std::optional<double> value) { news.push_back(cell + (value ? "+" : "-")); });
    s.set_value("a", 1);
    s.set_formula("b", {{1, "a"}});
    s.set_formula("a", {{1, "x"}});
    CHECK((news == std::vector<std::string>{"a+", "b+", "a-", "b-"}));
    s.set_value("x", 3);
    CHECK((news == std::vector<std::string>{"a+", "b+", "a-", "b-", "x+", "a+", "b+"}));
}

TEST(CyclesAreRefused) {
    Sheet s;
    CHECK(!s.set_formula("a", {{1, "a"}}));
    CHECK(s.set_formula("a", {{1, "b"}}));
    CHECK(s.set_formula("b", {{1, "c"}}));
    CHECK(!s.set_formula("c", {{1, "d"}, {1, "a"}}));
    s.set_value("c", 7);
    CHECK_EQ(s.get("a").value(), 7.0);
    // The old connection is gone, so this is possible now.
    s.set_value("a", 1);
    CHECK(s.set_formula("c", {{2, "a"}}));
    CHECK_EQ(s.get("b").value(), 2.0);
    CHECK(!s.set_formula("a", {{1, "b"}}));
}

TEST(EverythingIsReadyForTheListener) {
    Sheet* sheet = nullptr;
    std::map<std::string, int> count;
    std::vector<std::string> order;
    bool good = true;
    Sheet s([&](const std::string& cell, std::optional<double> value) {
        ++count[cell];
        order.push_back(cell);
        good = good && sheet->get(cell) == value;
        if (sheet->get("sum") && sheet->get("l") && sheet->get("r"))
            good = good && *sheet->get("sum") == *sheet->get("l") + *sheet->get("r");
    });
    sheet = &s;
    s.set_formula("sum", {{1, "l"}, {1, "r"}});
    s.set_formula("r", {{1, "deep"}});
    s.set_formula("deep", {{1, "x"}});
    s.set_formula("l", {{1, "x"}});
    s.set_value("x", 1);
    count.clear();
    order.clear();
    s.set_value("x", 2);
    CHECK(good);
    CHECK_EQ(count.size(), 5u);
    CHECK_EQ(count["sum"], 1);
    CHECK_EQ(order.front(), std::string("x"));
    CHECK_EQ(order.back(), std::string("sum"));
    CHECK(std::find(order.begin(), order.end(), "deep") < std::find(order.begin(), order.end(), "r"));
}
