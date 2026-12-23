#include <type_traits>
#include <utility>
#include <vector>

#include "shared_ptr.h"
#include "test.h"

TEST(CopiesOfWatchers) {
    CHECK(std::is_nothrow_move_constructible_v<WeakPtr<int>>);
    WeakPtr<int> kept;
    {
        SharedPtr<int> a(new int(1));
        std::vector<WeakPtr<int>> many(50, a);
        CHECK_EQ(a.use_count(), 1);
        kept = many[7];
        WeakPtr<int>& same = kept;
        kept = same;
        WeakPtr<int> moved = std::move(many[8]);
        CHECK(many[8].expired());
        CHECK(!moved.expired());
        a.reset();
        CHECK(moved.expired());
    }
    CHECK(kept.expired());
    kept = WeakPtr<int>();
    CHECK(kept.expired());
}

namespace {
struct Self {
    WeakPtr<Self> me;
    bool* gone;
    ~Self() { *gone = me.expired() && !me.lock(); }
};
}  // namespace

TEST(TheObjectWatchesItself) {
    bool gone = false;
    SharedPtr<Self> a(new Self{{}, &gone});
    a->me = a;
    a.reset();
    CHECK(gone);
}

TEST(TheWatcherOutlivesEverything) {
    WeakPtr<int> w = SharedPtr<int>(new int(3));
    CHECK(w.expired());
    const WeakPtr<int> v = w;
    w = WeakPtr<int>();
    CHECK(!v.lock());
}
