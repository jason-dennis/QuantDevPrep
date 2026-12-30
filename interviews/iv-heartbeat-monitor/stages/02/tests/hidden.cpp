#include <vector>

#include "monitor.h"
#include "test.h"

TEST(SortedByDeadline) {
    Monitor m(100);
    for (const int c : {4, 2, 8, 6}) m.heard(c, 0);
    m.set_timeout(8, 10);
    m.set_timeout(6, 200);
    CHECK_EQ(m.expired(1'000), (std::vector<int>{8, 2, 4, 6}));
}

TEST(TheOwnTimeoutStaysAndIsForgotten) {
    Monitor m(100);
    m.heard(1, 0);
    m.set_timeout(1, 10);
    m.heard(1, 50);
    CHECK_EQ(m.next_deadline().value(), 60);
    CHECK_EQ(m.expired(61), (std::vector<int>{1}));
    m.heard(1, 70);
    CHECK_EQ(m.next_deadline().value(), 170);
    m.set_timeout(1, 10);
    m.remove(1);
    m.heard(1, 100);
    CHECK_EQ(m.next_deadline().value(), 200);
}

TEST(ExpiresAtOnce) {
    Monitor m(1'000);
    m.heard(1, 0);
    m.heard(2, 0);
    CHECK(m.expired(500).empty());
    m.set_timeout(2, 100);
    CHECK_EQ(m.next_deadline().value(), 100);
    CHECK_EQ(m.expired(500), (std::vector<int>{2}));
    CHECK(!m.set_timeout(2, 100));
}

TEST(HeardTwiceAtTheSameTime) {
    Monitor m(5);
    m.heard(1, 0);
    m.heard(1, 0);
    CHECK_EQ(m.expired(6), (std::vector<int>{1}));
    CHECK(m.expired(7).empty());
}
