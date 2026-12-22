#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(ListsThatEnd) {
    Block a, b, c;
    CHECK(!has_circle(nullptr));
    CHECK(!has_circle(&a));
    a.next = &b;
    CHECK(!has_circle(&a));
    b.next = &c;
    CHECK(!has_circle(&a));
}

TEST(ListsThatDoNotEnd) {
    Block a, b, c;
    a.next = &b;
    b.next = &c;
    c.next = &b;
    CHECK(has_circle(&a));
    c.next = &a;
    CHECK(has_circle(&a));
    c.next = &c;
    CHECK(has_circle(&a));
}
