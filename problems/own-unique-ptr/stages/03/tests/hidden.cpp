#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "unique_ptr.h"

namespace {
int alive = 0;
struct Base {
    Base() { ++alive; }
    virtual ~Base() { --alive; }
};
struct Derived : Base {
    std::string text = "a text that is too long for the small buffer";
};
struct DeleteBase {
    void operator()(Base* b) const { delete b; }
};
}  // namespace

TEST(EverythingIsDeleted) {
    {
        UniquePtr<Base[]> many = make_unique_ptr<Base[]>(5);
        CHECK_EQ(alive, 5);
        many.reset(new Base[2]);
        CHECK_EQ(alive, 2);
        Base* raw = many.release();
        CHECK(!many);
        many = UniquePtr<Base[]>(raw);
        UniquePtr<Base> one = make_unique_ptr<Derived>();
        one = make_unique_ptr<Derived>();
        CHECK_EQ(alive, 3);
    }
    CHECK_EQ(alive, 0);
}

TEST(OtherDeleters) {
    CHECK(!(std::is_convertible_v<UniquePtr<Derived>, UniquePtr<Base, DeleteBase>>));
    CHECK((std::is_convertible_v<UniquePtr<Derived, DeleteBase>, UniquePtr<Base, DeleteBase>>));
    CHECK((std::is_assignable_v<UniquePtr<Base>&, UniquePtr<Derived>>));
    CHECK(!(std::is_assignable_v<UniquePtr<Derived>&, UniquePtr<Base>>));
    CHECK(!(std::is_assignable_v<UniquePtr<Base>&, UniquePtr<Derived>&>));
    CHECK((std::is_convertible_v<DefaultDelete<Derived>, DefaultDelete<Base>>));
    CHECK(!(std::is_convertible_v<DefaultDelete<Base>, DefaultDelete<Derived>>));
    CHECK(!(std::is_copy_constructible_v<UniquePtr<int[]>>));
}
