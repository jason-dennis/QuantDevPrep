#include "intrusive_list.h"
#include "test.h"

namespace {
struct Order : Link {
    explicit Order(int i) : id(i) {}
    int id;
};
}  // namespace

TEST(ExampleFromTheDescription) {
    Order a(1), b(2), c(3);
    IntrusiveList<Order> list;
    CHECK(list.empty() && list.front() == nullptr && list.back() == nullptr);
    list.push_back(a);
    list.push_back(b);
    list.push_front(c);
    CHECK_EQ(list.front()->id, 3);
    CHECK_EQ(list.back()->id, 2);
    IntrusiveList<Order>::remove(a);
    CHECK(!a.is_linked());
    CHECK(b.is_linked());
    list.push_back(c);
    CHECK_EQ(list.front()->id, 2);
    CHECK_EQ(list.back()->id, 3);
    list.clear();
    CHECK(list.empty() && !b.is_linked() && !c.is_linked());
}
