#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "device.h"
#include "test.h"

TEST(GuardOfTheExample) {
    int depth = 0;
    {
        ++depth;
        AtExit guard([&] { --depth; });
        CHECK_EQ(depth, 1);
    }
    CHECK_EQ(depth, 0);
    std::string order;
    {
        AtExit a([&] { order += "a"; });
        AtExit b([&] { order += "b"; });
        AtExit c([&] { order += "c"; });
        b.cancel();
    }
    CHECK_EQ(order, std::string("ca"));
}

TEST(OpenNumbers) {
    CHECK(open_all_numbers({"a", "b"}) == (std::vector<int>{0, 1}));
    CHECK_EQ(device::state().open.size(), 2u);
    bool thrown = false;
    try {
        open_all_numbers({"c", "d", ""});
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(device::state().open.size(), 2u);
    CHECK_EQ(device::state().wrong_closes, 0);
}
