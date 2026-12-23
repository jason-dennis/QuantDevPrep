#include <string>
#include <type_traits>
#include <utility>

#include "shared_ptr.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    SharedPtr<std::string> a(new std::string("hi"));
    SharedPtr<std::string> b = a;
    CHECK_EQ(a.use_count(), 2);
    CHECK(a.get() == b.get());
    a.reset();
    CHECK(!a);
    CHECK_EQ(a.use_count(), 0);
    CHECK_EQ(b.use_count(), 1);
    CHECK_EQ(*b, std::string("hi"));
    const SharedPtr<std::string> c = std::move(b);
    CHECK(!b);
    CHECK_EQ(c.use_count(), 1);
    CHECK_EQ(c->size(), 2u);
}

TEST(TheRightProperties) {
    CHECK(std::is_nothrow_move_constructible_v<SharedPtr<int>>);
    CHECK(!(std::is_convertible_v<int*, SharedPtr<int>>));
    CHECK(!(std::is_convertible_v<SharedPtr<int>, bool>));
}
