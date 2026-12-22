#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "small_vector.h"
#include "test.h"

template <class V>
static V filled(int count) {
    V v;
    for (int i = 0; i < count; ++i) v.push_back(std::to_string(i));
    return v;
}
using Strings = SmallVector<std::string, 3>;

TEST(CopiesAreIndependent) {
    for (const int count : {2, 7}) {
        Strings a = filled<Strings>(count);
        Strings b = a;
        b[0] = "changed";
        CHECK_EQ(a[0], "0");
        CHECK_EQ(b.size(), a.size());
        a = b;
        CHECK_EQ(a[0], "changed");
    }
}

TEST(MovingTheHeapKeepsTheMemory) {
    Strings a = filled<Strings>(7);
    const std::string* memory = a.begin();
    Strings b = std::move(a);
    CHECK(b.begin() == memory);
    CHECK_EQ(b.size(), 7u);
    CHECK_EQ(a.size(), 0u);
    CHECK(a.is_inline());
    a.push_back("again");
    CHECK_EQ(a[0], "again");
}

TEST(MovingInlineElements) {
    Strings a = filled<Strings>(2);
    Strings b = std::move(a);
    CHECK(b.is_inline());
    CHECK_EQ(b[1], "1");
    CHECK_EQ(a.size(), 0u);
}

TEST(MoveIsNoexcept) {
    CHECK(std::is_nothrow_move_constructible_v<Strings>);
    CHECK(std::is_nothrow_move_assignable_v<Strings>);
}
