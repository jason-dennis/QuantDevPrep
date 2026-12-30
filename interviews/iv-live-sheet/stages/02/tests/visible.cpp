#include <optional>
#include <string>
#include <vector>

#include "sheet.h"
#include "test.h"

TEST(Example) {
    std::vector<std::string> news;
    Sheet s([&](const std::string& cell, std::optional<double> value) {
        news.push_back(cell + " " + (value ? std::to_string(static_cast<int>(*value)) : "-"));
    });
    s.set_value("a", 1);
    CHECK(s.set_formula("b", {{2, "a"}}));
    CHECK(s.set_formula("c", {{1, "a"}, {1, "b"}}));
    CHECK((news == std::vector<std::string>{"a 1", "b 2", "c 3"}));
    news.clear();
    s.set_value("a", 10);
    CHECK((news == std::vector<std::string>{"a 10", "b 20", "c 30"}));
    CHECK(!s.set_formula("a", {{1, "c"}}));
    CHECK_EQ(s.get("a").value(), 10.0);
}
