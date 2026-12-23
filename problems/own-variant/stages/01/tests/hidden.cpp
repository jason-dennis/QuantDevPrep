#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "variant.h"

namespace {
int first_alive = 0, second_alive = 0;
struct First {
    First() { ++first_alive; }
    First(const First&) { ++first_alive; }
    ~First() { --first_alive; }
};
struct Second {
    explicit Second(int v) : value(v) { ++second_alive; }
    Second(const Second& o) : value(o.value) { ++second_alive; }
    ~Second() { --second_alive; }
    int value;
};
struct alignas(32) Wide {
    char c = 'w';
};
}  // namespace

TEST(TheRightDestructor) {
    {
        Variant<First, Second> v;
        CHECK_EQ(first_alive, 1);
        CHECK_EQ(v.emplace<Second>(4).value, 4);
        CHECK_EQ(first_alive, 0);
        CHECK_EQ(second_alive, 1);
        v.emplace<Second>(5);
        CHECK_EQ(second_alive, 1);
        v.emplace<First>();
        CHECK_EQ(second_alive, 0);
        CHECK_EQ(first_alive, 1);
        v.emplace<Second>(6);
    }
    CHECK_EQ(first_alive + second_alive, 0);
}

TEST(OnlyTheseTypes) {
    using V = Variant<int, std::string>;
    CHECK((std::is_constructible_v<V, int>));
    CHECK((std::is_constructible_v<V, const std::string&>));
    CHECK(!(std::is_constructible_v<V, double>));
    CHECK(!(std::is_constructible_v<V, const char*>));
    CHECK(!(std::is_constructible_v<V, char>));
}

TEST(SizeAndAlignment) {
    CHECK((sizeof(Variant<char, double>) <= 16));
    CHECK((sizeof(Variant<std::string, int, double>) <= sizeof(std::string) + 8));
    Variant<char, Wide> v;
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(&v.emplace<Wide>()) % 32, 0u);
    CHECK_EQ(get<Wide>(v).c, 'w');
}

TEST(MoveOnlyAndConst) {
    Variant<int, std::unique_ptr<int>> v(std::make_unique<int>(3));
    CHECK_EQ(*get<std::unique_ptr<int>>(v), 3);
    const auto& fixed = v;
    CHECK((std::is_same_v<decltype(get<int>(fixed)), const int&>));
    CHECK((std::is_same_v<decltype(get_if<int>(fixed)), const int*>));
}
