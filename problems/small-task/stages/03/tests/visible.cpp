#include <array>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "small_task.h"
#include "test.h"

TEST(ParametersAndResults) {
    SmallFunction<int(int, int)> add = [](int a, int b) { return a + b; };
    CHECK_EQ(add(2, 3), 5);
    SmallFunction<std::size_t(const std::string&)> length = &std::string::size;
    CHECK_EQ(length("four"), 4u);
    int calls = 0;
    Task task([&calls] { return ++calls; });
    task();
    CHECK_EQ(calls, 1);
}

TEST(WhatFits) {
    using F = SmallFunction<int(int), 8>;
    CHECK(std::is_constructible_v<F, long (*)(int)>);
    CHECK(!std::is_constructible_v<F, std::string>);
    CHECK(!std::is_constructible_v<F, int (*)(std::string)>);
    const auto large = [data = std::array<char, 9>{}](int) { return static_cast<int>(data[0]); };
    CHECK(!std::is_constructible_v<F, decltype(large)>);
    CHECK(std::is_constructible_v<SmallFunction<int(int), 9>, decltype(large)>);
}
