#include <vector>

#include "monitor.h"
#include "test.h"

TEST(Example) {
    Monitor m(100);
    m.heard(1, 0);
    m.heard(2, 50);
    m.heard(1, 60);
    CHECK(m.expired(150).empty());
    CHECK_EQ(m.expired(151), (std::vector<int>{2}));
    CHECK_EQ(m.expired(400), (std::vector<int>{1}));
    CHECK(m.expired(500).empty());
}
