#include <stdexcept>
#include <vector>

#include "device.h"
#include "test.h"

TEST(TwoDevices) {
    write_twice("a", "b", {"x", "y"});
    CHECK(device::state().written == "0:x 1:x 0:y 1:y ");
    CHECK_EQ(device::state().open.size(), 0u);
    bool thrown = false;
    try {
        open_all({"a", "b", ""});
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
}
