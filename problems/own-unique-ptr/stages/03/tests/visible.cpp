#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "unique_ptr.h"

namespace {
struct Shape {
    virtual ~Shape() = default;
    virtual int area() const { return 0; }
};
struct Square : Shape {
    explicit Square(int s) : side(s) {}
    int area() const override { return side * side; }
    int side;
};
}  // namespace

TEST(BaseClasses) {
    UniquePtr<Shape> s = make_unique_ptr<Square>(5);
    CHECK_EQ(s->area(), 25);
    s = make_unique_ptr<Square>(3);
    CHECK_EQ(s->area(), 9);
}

TEST(Arrays) {
    auto numbers = make_unique_ptr<int[]>(4);
    for (std::size_t i = 0; i < 4; ++i) CHECK_EQ(numbers[i], 0);
    numbers[3] = 7;
    const UniquePtr<int[]> other = std::move(numbers);
    CHECK(!numbers);
    CHECK_EQ(other[3], 7);
    CHECK_EQ(sizeof(other), sizeof(int*));
}

TEST(OnlyAllowedConversions) {
    CHECK((std::is_convertible_v<UniquePtr<Square>, UniquePtr<Shape>>));
    CHECK(!(std::is_convertible_v<UniquePtr<Shape>, UniquePtr<Square>>));
    CHECK(!(std::is_convertible_v<UniquePtr<Square[]>, UniquePtr<Shape[]>>));
    CHECK(!(std::is_convertible_v<UniquePtr<int[]>, UniquePtr<int>>));
    CHECK(!(std::is_convertible_v<UniquePtr<int>, UniquePtr<int[]>>));
}
