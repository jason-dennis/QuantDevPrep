#include <cstdlib>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

#include "shared_ptr.h"
#include "test.h"

namespace {
int alive = 0;
struct Base {  // no virtual destructor
    int value = 1;
};
struct Derived : Base {
    Derived() { ++alive; }
    ~Derived() { --alive; }
    std::vector<int> data = std::vector<int>(100);
};
struct Node {
    SharedPtr<Node> next;
    Node() { ++alive; }
    ~Node() { --alive; }
};
}  // namespace

TEST(BaseClassesWithoutAVirtualDestructor) {
    {
        SharedPtr<Base> a(new Derived);
        const SharedPtr<Derived> d(new Derived);
        SharedPtr<Base> b = d;
        CHECK_EQ(d.use_count(), 2);
        CHECK_EQ(alive, 2);
        a = b;
        CHECK_EQ(alive, 1);
        CHECK_EQ(d.use_count(), 3);
    }
    CHECK_EQ(alive, 0);
    CHECK((std::is_convertible_v<SharedPtr<Derived>, SharedPtr<Base>>));
    CHECK(!(std::is_convertible_v<SharedPtr<Base>, SharedPtr<Derived>>));
}

TEST(AssignedToItself) {
    SharedPtr<Derived> a(new Derived);
    const SharedPtr<Derived> b = a;
    a = b;
    CHECK_EQ(a.use_count(), 2);
    SharedPtr<Derived>& same = a;
    a = same;
    CHECK_EQ(a.use_count(), 2);
    a = std::move(same);
    CHECK_EQ(a.use_count(), 2);
    CHECK_EQ(alive, 1);
}

TEST(AssignAPartOfTheObject) {
    {
        SharedPtr<Node> list(new Node);
        list->next = SharedPtr<Node>(new Node);
        // The old object owns the one that is assigned.
        list = list->next;
        CHECK_EQ(alive, 1);
        CHECK_EQ(list.use_count(), 1);
    }
    CHECK_EQ(alive, 0);
}

TEST(EmptyPointers) {
    SharedPtr<int> a(static_cast<int*>(nullptr));
    CHECK_EQ(a.use_count(), 0);
    const SharedPtr<int> b = a;
    CHECK_EQ(b.use_count(), 0);
    a.reset();
    a = b;
    CHECK(!a);
}
