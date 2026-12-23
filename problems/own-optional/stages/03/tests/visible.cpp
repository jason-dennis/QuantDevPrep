#include <cmath>
#include <memory>
#include <string>
#include <utility>

#include "optional.h"
#include "test.h"

namespace {
int calls = 0;
Optional<int> parse(const std::string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos) return {};
    return std::stoi(text);
}
Optional<double> root(int x) {
    ++calls;
    if (x < 0) return {};
    return std::sqrt(x);
}
double calculate(const std::string& text) {
    return Optional<std::string>(text).and_then(parse).and_then(root).transform([](double d) { return d + 1; }).value_or(0.0);
}
}  // namespace

TEST(ChainOfTheExample) {
    CHECK_EQ(calculate("16"), 5.0);
    CHECK_EQ(calls, 1);
    CHECK_EQ(calculate("abc"), 0.0);
    CHECK_EQ(calls, 1);
}

TEST(OrElse) {
    const Optional<int> empty, full = 1;
    CHECK_EQ(*empty.or_else([] { return Optional<int>(2); }), 2);
    CHECK_EQ(*full.or_else([] { return Optional<int>(2); }), 1);
    CHECK(!empty.or_else([] { return Optional<int>(); }));
}
