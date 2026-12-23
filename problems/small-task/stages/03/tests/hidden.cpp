#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "small_task.h"
#include "test.h"

namespace {
struct CanThrow {
    CanThrow() = default;
    CanThrow(CanThrow&&) noexcept(false) {}
    void operator()() const {}
};
struct alignas(64) WideAlignment {
    void operator()() const {}
};
struct Copies {
    int* copies;
    explicit Copies(int& c) : copies(&c) {}
    Copies(const Copies& other) : copies(other.copies) { ++*copies; }
    Copies(Copies&&) noexcept = default;
};
}  // namespace

TEST(WhatDoesNotFit) {
    CHECK(!std::is_constructible_v<Task, CanThrow>);
    CHECK(!std::is_constructible_v<SmallFunction<void(), 256>, WideAlignment>);
    auto unique = [p = std::unique_ptr<int>()] { (void)p; };
    CHECK(std::is_constructible_v<Task, decltype(unique)>);
    CHECK(!std::is_constructible_v<Task, decltype(unique)&>);
    CHECK(!std::is_constructible_v<SmallFunction<std::string()>, int (*)()>);
    CHECK(!std::is_copy_constructible_v<Task>);
    CHECK(std::is_nothrow_move_constructible_v<SmallFunction<int(int)>>);
}

TEST(ReferencesAndValues) {
    SmallFunction<void(int&)> increment = [](int& x) { ++x; };
    int x = 1;
    increment(x);
    CHECK_EQ(x, 2);

    SmallFunction<int&(std::vector<int>&)> front = [](std::vector<int>& v) -> int& { return v.front(); };
    std::vector<int> v{1, 2};
    front(v) = 7;
    CHECK_EQ(v[0], 7);

    SmallFunction<std::unique_ptr<int>(std::unique_ptr<int>)> twice = [](std::unique_ptr<int> p) {
        *p *= 2;
        return p;
    };
    CHECK_EQ(*twice(std::make_unique<int>(21)), 42);
}

TEST(NoUnnecessaryCopies) {
    int copies = 0;
    const Copies value(copies);
    SmallFunction<void(const Copies&)> by_reference = [](const Copies&) {};
    by_reference(value);
    CHECK_EQ(copies, 0);
    SmallFunction<void(Copies)> by_value = [](Copies) {};
    by_value(value);
    CHECK_EQ(copies, 1);
    by_value(Copies(copies));
    CHECK_EQ(copies, 1);
}

TEST(EmptyWithAResult) {
    SmallFunction<int(int)> f;
    bool thrown = false;
    try {
        f(1);
    } catch (const std::bad_function_call&) {
        thrown = true;
    }
    CHECK(thrown);
    f = [n = 10](int a) mutable { return n += a; };
    CHECK_EQ(f(1), 11);
    CHECK_EQ(f(1), 12);
    SmallFunction<int(int)> g = std::move(f);
    CHECK(!f);
    CHECK_EQ(g(1), 13);
}

TEST(ACopyOfALambda) {
    const auto shared = std::make_shared<int>(5);
    const auto lambda = [shared] { return *shared; };
    {
        SmallFunction<int()> f = lambda;
        CHECK_EQ(f(), 5);
        CHECK_EQ(shared.use_count(), 3);
    }
    CHECK_EQ(shared.use_count(), 2);
}
