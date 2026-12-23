#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "test.h"
#include "variant.h"

TEST(AssignTheExample) {
    Variant<int, std::string> a(std::string("hi")), b(5);
    b = a;
    CHECK_EQ(get<std::string>(b), std::string("hi"));
    a = 7;
    CHECK_EQ(a.index(), 0u);
    CHECK_EQ(get<int>(a), 7);
    CHECK_EQ(get<std::string>(b), std::string("hi"));
}

TEST(InAVector) {
    std::vector<Variant<int, std::string>> all;
    for (int i = 0; i < 50; ++i) {
        if (i % 2) all.push_back(i);
        else all.push_back(std::string(static_cast<std::size_t>(i), 'x'));
    }
    const auto copy = all;
    all.clear();
    CHECK_EQ(get<int>(copy[49]), 49);
    CHECK_EQ(get<std::string>(copy[48]).size(), 48u);
}
