#include <type_traits>
#include <utility>

#include "shared_ptr.h"
#include "test.h"

TEST(WatchTheExample) {
    WeakPtr<int> w;
    CHECK(w.expired());
    CHECK(!w.lock());
    {
        SharedPtr<int> a(new int(5));
        w = a;
        CHECK_EQ(a.use_count(), 1);
        CHECK_EQ(*w.lock(), 5);
        CHECK_EQ(a.use_count(), 1);
        CHECK(!w.expired());
        const SharedPtr<int> b = w.lock();
        CHECK_EQ(a.use_count(), 2);
    }
    CHECK(w.expired());
    CHECK(!w.lock());
}

namespace {
int alive = 0;
struct Person {
    Person() { ++alive; }
    ~Person() { --alive; }
    SharedPtr<Person> child;
    WeakPtr<Person> parent;
};
}  // namespace

TEST(ParentAndChild) {
    {
        SharedPtr<Person> parent(new Person);
        parent->child = SharedPtr<Person>(new Person);
        parent->child->parent = parent;
        CHECK(parent->child->parent.lock().get() == parent.get());
        CHECK_EQ(alive, 2);
    }
    CHECK_EQ(alive, 0);
}
