#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "unique_ptr.h"

TEST(ExampleFromTheDescription) {
    UniquePtr<std::string> a(new std::string("hi"));
    CHECK_EQ(a->size(), 2u);
    UniquePtr<std::string> b = std::move(a);
    CHECK(!a);
    CHECK_EQ(*b, std::string("hi"));
    b.reset(new std::string("yo"));
    CHECK_EQ(*b, std::string("yo"));
    delete b.release();
    CHECK(b.get() == nullptr);
}

TEST(TheRightProperties) {
    using P = UniquePtr<int>;
    CHECK(!std::is_copy_constructible_v<P>);
    CHECK(!std::is_copy_assignable_v<P>);
    CHECK(std::is_nothrow_move_constructible_v<P>);
    CHECK(std::is_nothrow_move_assignable_v<P>);
    CHECK(!(std::is_convertible_v<int*, P>));
    CHECK(!(std::is_convertible_v<P, bool>));
    CHECK_EQ(sizeof(P), sizeof(int*));
}
