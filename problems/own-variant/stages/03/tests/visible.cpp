#include <string>
#include <type_traits>

#include "test.h"
#include "variant.h"

TEST(VisitTheExample) {
    Variant<int, std::string> v(std::string("four"));
    const auto size = Overloaded{[](int i) { return i; }, [](const std::string& s) { return static_cast<int>(s.size()); }};
    CHECK_EQ(visit(size, v), 4);
    visit([](auto& x) { x += x; }, v);
    CHECK_EQ(get<std::string>(v), std::string("fourfour"));
    v = 21;
    visit([](auto& x) { x += x; }, v);
    CHECK_EQ(visit(size, v), 42);
}
