#include <stdexcept>
#include <string>
#include <vector>

#include "device.h"
#include "test.h"

namespace {
bool throws(auto function) {
    try {
        function();
        return false;
    } catch (const std::runtime_error&) {
        return true;
    }
}
}  // namespace

TEST(EveryWayOut) {
    CHECK(throws([] { write_twice("", "b", {"x"}); }));
    CHECK(throws([] { write_twice("a", "", {"x"}); }));
    CHECK(device::state().written.empty());
    CHECK(throws([] { write_twice("a", "b", {"x", "broken", "y"}); }));
    CHECK(device::state().written == "0:x 1:x ");
    CHECK(!throws([] { write_twice("a", "b", {}); }));
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
}

TEST(OpenAll) {
    {
        std::vector<Device> devices = open_all({"a", "b", "c"});
        CHECK_EQ(devices.size(), 3u);
        for (std::size_t i = 0; i < 3; ++i) CHECK_EQ(devices[i].number(), static_cast<int>(i));
        CHECK(open_all({}).empty());
        device::state().limit = 5;
        CHECK(throws([] { open_all({"d", "e", "f"}); }));
        CHECK_EQ(device::state().open.size(), 3u);
        devices[1].write("x");
    }
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
}
