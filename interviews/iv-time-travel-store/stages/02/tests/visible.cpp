#include <string>
#include <vector>

#include "store.h"
#include "test.h"

TEST(Example) {
    Store s;
    s.set("risk.max", "5", 100);
    s.set("risk.min", "1", 200);
    s.set("risk.max", "4", 50);
    s.set("name", "x", 0);
    CHECK_EQ(s.get("risk.max", 60).value(), std::string("4"));
    CHECK_EQ(s.keys("risk.", 100), (std::vector<std::string>{"risk.max"}));
    CHECK_EQ(s.keys("risk.", 200), (std::vector<std::string>{"risk.max", "risk.min"}));
    const auto h = s.history("risk.max");
    CHECK_EQ(h.size(), 2u);
    CHECK(h[0].first == 50 && h[0].second == "4");
    CHECK(h[1].first == 100 && h[1].second == "5");
}
