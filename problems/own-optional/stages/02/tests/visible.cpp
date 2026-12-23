#include <string>
#include <utility>
#include <vector>

#include "optional.h"
#include "test.h"

TEST(AssignTheExample) {
    Optional<std::string> a = std::string("hi"), b;
    CHECK(!(a == b));
    b = a;
    CHECK(a == b);
    b = std::string("yo");
    CHECK(!(a == b));
    CHECK_EQ(*a, std::string("hi"));
    a = Optional<std::string>();
    CHECK(!a.has_value());
    CHECK(a == Optional<std::string>());
}

TEST(InAVector) {
    std::vector<Optional<std::string>> all(10);
    for (std::size_t i = 0; i < 10; i += 2) all[i] = std::string(i, 'x');
    const auto copy = all;
    all.resize(100);
    for (std::size_t i = 0; i < 10; ++i) CHECK(copy[i] == all[i]);
}
