#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "variant.h"

TEST(TheTypeOfTheResult) {
    const Variant<int, double> v(3);
    const auto half = [](auto x) { return x / 2; };
    CHECK((std::is_same_v<decltype(visit(half, v)), double>));
    CHECK_EQ(visit(half, v), 1.0);
    std::string events;
    visit([&](const auto& x) { events += std::to_string(sizeof(x)); }, v);
    CHECK_EQ(events, std::to_string(sizeof(int)));
}

TEST(ConstAndNoCopies) {
    struct NoCopy {
        NoCopy() = default;
        NoCopy(const NoCopy&) = delete;
        int value = 3;
    };
    Variant<NoCopy, int> v;
    CHECK((visit([](auto& x) { return !std::is_const_v<std::remove_reference_t<decltype(x)>>; }, v)));
    const auto& fixed = v;
    CHECK((visit([](auto& x) { return std::is_const_v<std::remove_reference_t<decltype(x)>>; }, fixed)));
    visit(Overloaded{[](NoCopy& n) { n.value = 8; }, [](int&) {}}, v);
    CHECK_EQ(get<NoCopy>(v).value, 8);
}

namespace {
template <int N>
struct Number {
    int value = N;
};
}  // namespace

TEST(EveryType) {
    Variant<Number<0>, Number<1>, Number<2>, Number<3>, Number<4>, Number<5>> v;
    const auto value = [](const auto& n) { return n.value; };
    CHECK_EQ(visit(value, v), 0);
    v = Number<3>();
    CHECK_EQ(visit(value, v), 3);
    v.emplace<Number<5>>();
    CHECK_EQ(visit(value, v), 5);
}

TEST(AFunctionWithAState) {
    Variant<int, char> v(1);
    auto counter = [n = 0](const auto&) mutable { return ++n; };
    visit(counter, v);
    visit(counter, v);
    CHECK_EQ(visit(counter, v), 3);
}
