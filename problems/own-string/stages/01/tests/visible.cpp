#include <string_view>
#include <type_traits>
#include <utility>

#include "own_string.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    const String a = "hello";
    String b = a;
    b += " world";
    CHECK_EQ(b.size(), 11u);
    CHECK_EQ(a.size(), 5u);
    b[0] = 'j';
    CHECK_EQ(std::string_view(b), std::string_view("jello world"));
    CHECK_EQ(std::string_view(b.c_str()), std::string_view("jello world"));
    const String c = std::move(b);
    CHECK(b.empty());
    CHECK_EQ(std::string_view(c), std::string_view("jello world"));
}

TEST(EmptyTexts) {
    String s;
    CHECK(s.empty());
    CHECK_EQ(s.c_str()[0], '\0');
    s.append("");
    CHECK_EQ(s.c_str()[0], '\0');
    CHECK(std::is_nothrow_move_constructible_v<String>);
    CHECK(std::is_nothrow_move_assignable_v<String>);
}
