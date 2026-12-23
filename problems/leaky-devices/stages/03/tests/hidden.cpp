#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include "device.h"
#include "test.h"

TEST(WithAnException) {
    int calls = 0;
    try {
        AtExit guard([&] { ++calls; });
        throw std::runtime_error("out");
    } catch (const std::runtime_error&) {
        ++calls;
    }
    CHECK_EQ(calls, 2);
    const auto leave = [&] {
        AtExit guard([&] { ++calls; });
        if (calls > 0) return true;
        return false;
    };
    CHECK(leave());
    CHECK_EQ(calls, 3);
}

TEST(NoCopies) {
    auto function = [p = std::make_unique<int>(1)] { ++*p; };
    using Guard = AtExit<decltype(function)>;
    CHECK(!std::is_copy_constructible_v<Guard>);
    CHECK(!std::is_move_constructible_v<Guard>);
    CHECK(!std::is_copy_assignable_v<Guard>);
    Guard guard(std::move(function));
    guard.cancel();
    guard.cancel();
}

TEST(NumbersWithALimit) {
    device::state().limit = 3;
    bool thrown = false;
    try {
        open_all_numbers({"a", "b", "c", "d"});
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(open_all_numbers({"a", "b", "c"}).size(), 3u);
    CHECK(open_all_numbers({}).empty());
}
