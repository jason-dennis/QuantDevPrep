#include <stdexcept>
#include <type_traits>
#include <utility>

#include "device.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    {
        Device a("printer");
        CHECK_EQ(a.number(), 0);
        CHECK(a.is_open());
        Device b = std::move(a);
        CHECK(!a.is_open());
        CHECK(b.is_open());
        b.write("hi");
    }
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
    CHECK(device::state().written == "0:hi ");
    CHECK(!std::is_copy_constructible_v<Device>);
}

TEST(OpenDoesNotWork) {
    bool thrown = false;
    try {
        Device nothing("");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK_EQ(device::state().wrong_closes, 0);
}
