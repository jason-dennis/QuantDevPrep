#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "device.h"
#include "test.h"

TEST(TheTargetWasOpen) {
    {
        Device a("a"), b("b");
        a = std::move(b);
        CHECK_EQ(device::state().open.size(), 1u);
        CHECK(device::state().open.contains(1));
        CHECK_EQ(a.number(), 1);
        CHECK(!b.is_open());
        b = std::move(a);
        CHECK(b.is_open() && !a.is_open());
        Device& same = b;
        b = std::move(same);
        CHECK(b.is_open());
        b.write("x");
    }
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
}

TEST(WriteDoesNotWork) {
    {
        Device a("a");
        for (int i = 0; i < 2; ++i) {
            bool thrown = false;
            try {
                a.write("broken");
            } catch (const std::runtime_error&) {
                thrown = true;
            }
            CHECK(thrown);
            CHECK(a.is_open());
        }
        a.write("ok");
        CHECK(device::state().written == "0:ok ");
    }
    CHECK_EQ(device::state().wrong_closes, 0);
}

TEST(CloseTwice) {
    {
        Device a("a"), b("b");
        a.close();
        CHECK(!a.is_open());
        Device c("c");  // gets the number that is free again
        CHECK_EQ(c.number(), 0);
        a.close();
        CHECK(c.is_open() && device::state().open.contains(0));
        c.write("still there");
        bool thrown = false;
        try {
            a.write("closed");
        } catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
    }
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
}

TEST(ManyDevices) {
    device::state().limit = 20;
    {
        std::vector<Device> all;
        for (int i = 0; i < 20; ++i) all.emplace_back("d");
        for (int i = 0; i < 5; ++i) {
            try {
                Device one_more("d");
                CHECK(false);
            } catch (const std::runtime_error&) {
            }
        }
        all.erase(all.begin() + 3, all.begin() + 10);
        CHECK_EQ(device::state().open.size(), 13u);
        for (Device& d : all) d.write("x");
    }
    CHECK_EQ(device::state().open.size(), 0u);
    CHECK_EQ(device::state().wrong_closes, 0);
    CHECK(std::is_nothrow_move_constructible_v<Device> && std::is_nothrow_move_assignable_v<Device>);
}
