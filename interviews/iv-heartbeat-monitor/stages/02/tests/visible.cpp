#include <vector>

#include "monitor.h"
#include "test.h"

TEST(Example) {
    Monitor m(100);
    CHECK(!m.next_deadline().has_value());
    m.heard(1, 0);
    m.heard(2, 10);
    CHECK(m.set_timeout(1, 500));
    CHECK_EQ(m.next_deadline().value(), 110);
    CHECK_EQ(m.expired(111), (std::vector<int>{2}));
    CHECK_EQ(m.next_deadline().value(), 500);
    CHECK(m.remove(1));
    CHECK(!m.remove(1));
    CHECK(!m.set_timeout(1, 5));
}
