#include <utility>
#include <vector>

#include "test.h"
#include "unique_ptr.h"

namespace {
int alive = 0;
struct Counted {
    explicit Counted(int v) : value(v) { ++alive; }
    ~Counted() { --alive; }
    int value;
};
}  // namespace

TEST(DeletedAtTheRightMoment) {
    {
        UniquePtr<Counted> a(new Counted(1));
        UniquePtr<Counted> b(new Counted(2));
        CHECK_EQ(alive, 2);
        a = std::move(b);
        CHECK_EQ(alive, 1);
        CHECK_EQ(a->value, 2);
        CHECK(!b);
        a.reset();
        CHECK_EQ(alive, 0);
        a.reset();
        b = std::move(a);
        CHECK(!a && !b);
    }
    CHECK_EQ(alive, 0);
}

TEST(MovedToItself) {
    UniquePtr<Counted> a(new Counted(5));
    UniquePtr<Counted>& same = a;
    a = std::move(same);
    CHECK(static_cast<bool>(a));
    CHECK_EQ(a->value, 5);
}

namespace {
struct Watcher {
    UniquePtr<Watcher>* owner;
    bool* saw_the_new_state;
    ~Watcher() {
        if (owner) *saw_the_new_state = owner->get() != this;
    }
};
}  // namespace

TEST(ResetStoresFirst) {
    bool ok = false;
    UniquePtr<Watcher> p;
    p.reset(new Watcher{&p, &ok});
    p.reset(new Watcher{nullptr, nullptr});
    CHECK(ok);
}

TEST(InAVector) {
    {
        std::vector<UniquePtr<Counted>> all;
        for (int i = 0; i < 100; ++i) all.push_back(UniquePtr<Counted>(new Counted(i)));
        CHECK_EQ(alive, 100);
        CHECK_EQ(all[42]->value, 42);
        const UniquePtr<Counted>& constant = all[7];
        constant->value = 70;
        CHECK_EQ((*constant).value, 70);
    }
    CHECK_EQ(alive, 0);
}
