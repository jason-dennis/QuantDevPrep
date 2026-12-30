#include <optional>
#include <string>
#include <vector>

#include "sheet.h"
#include "test.h"

TEST(Group) {
    std::vector<std::string> news;
    Sheet s([&](const std::string& cell, std::optional<double> value) {
        news.push_back(cell + " " + std::to_string(static_cast<int>(value.value_or(-1))));
    });
    s.set_value("a", 1);
    s.set_value("b", 1);
    s.set_formula("sum", {{1, "a"}, {1, "b"}});
    news.clear();
    s.begin();
    s.set_value("a", 2);
    s.set_value("b", 3);
    s.set_value("a", 1);
    CHECK(news.empty());
    s.commit();
    CHECK((news == std::vector<std::string>{"b 3", "sum 4"}));
}

TEST(LongChain) {
    Sheet s;
    s.set_value("c0", 1);
    for (int i = 1; i <= 1'000; ++i) s.set_formula("c" + std::to_string(i), {{1, "c" + std::to_string(i - 1)}});
    s.set_value("c0", 5);
    CHECK_EQ(s.get("c1000").value(), 5.0);
}
