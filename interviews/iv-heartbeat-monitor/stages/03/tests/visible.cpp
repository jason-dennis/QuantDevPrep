#include <vector>

#include "monitor.h"
#include "test.h"

TEST(StillTheSame) {
    Monitor m(100);
    m.heard(1, 0);
    m.heard(2, 10);
    m.heard(1, 20);
    CHECK_EQ(m.next_deadline().value(), 110);
    CHECK(m.set_timeout(2, 300));
    CHECK_EQ(m.expired(500), (std::vector<int>{1, 2}));
}
