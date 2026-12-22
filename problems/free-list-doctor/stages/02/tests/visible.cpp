#include "block.h"
#include "free_list.h"
#include "test.h"

TEST(ReportOfTheExample) {
    Block a, b, c, d;
    a.next = &b;
    b.next = &c;
    c.next = &d;
    d.next = &b;
    const ListReport r = inspect(&a);
    CHECK_EQ(r.blocks, 4u);
    CHECK_EQ(r.circle_length, 3u);
    CHECK(r.circle_start == &b);
}

TEST(ReportOfAHealthyList) {
    Block a, b;
    a.next = &b;
    CHECK_EQ(inspect(&a).blocks, 2u);
    CHECK_EQ(inspect(&a).circle_length, 0u);
    CHECK(inspect(&a).circle_start == nullptr);
    CHECK_EQ(inspect(nullptr).blocks, 0u);
}
