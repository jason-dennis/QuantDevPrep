#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "test.h"
#include "variant.h"

namespace {
int alive = 0;
std::string events;
struct Spy {
    explicit Spy(int v) : value(v) {
        if (v < 0) throw std::runtime_error("negative");
        ++alive;
    }
    Spy(const Spy& o) : value(o.value) {
        if (value == 13) throw std::runtime_error("13");
        ++alive;
        events += "copy ";
    }
    Spy(Spy&& o) noexcept : value(o.value) {
        ++alive;
        o.value = 0;
    }
    Spy& operator=(const Spy& o) {
        value = o.value;
        events += "copy= ";
        return *this;
    }
    Spy& operator=(Spy&& o) noexcept {
        value = std::exchange(o.value, 0);
        events += "move= ";
        return *this;
    }
    ~Spy() { --alive; }
    int value;
};
using V = Variant<std::string, Spy>;
const std::string kLong = "a text that is too long for the small buffer";
}  // namespace

TEST(SameTypeIsAssigned) {
    V a(Spy(1)), b(Spy(2));
    events.clear();
    a = b;
    CHECK_EQ(events, std::string("copy= "));
    a = std::move(b);
    CHECK_EQ(events, std::string("copy= move= "));
    CHECK_EQ(get<Spy>(a).value, 2);
    CHECK_EQ(b.index(), 1u);
}

TEST(TheOldValueSurvives) {
    {
        V a(kLong);
        const V b(Spy(13));
        for (int i = 0; i < 2; ++i) {
            bool thrown = false;
            try {
                if (i == 0) a = b;
                else a.emplace<Spy>(-1);
            } catch (const std::runtime_error&) {
                thrown = true;
            }
            CHECK(thrown);
            CHECK_EQ(get<std::string>(a), kLong);
        }
        a.emplace<Spy>(4);
        a = V(kLong);
        CHECK_EQ(get<std::string>(a), kLong);
    }
    CHECK_EQ(alive, 0);
}

TEST(MovedValues) {
    using M = Variant<int, std::unique_ptr<int>>;
    CHECK(std::is_nothrow_move_constructible_v<M>);
    CHECK(std::is_nothrow_move_assignable_v<M>);
    M a(std::make_unique<int>(5)), b;
    b = std::move(a);
    CHECK_EQ(a.index(), 1u);
    CHECK(get<std::unique_ptr<int>>(a) == nullptr);
    const M c = std::move(b);
    CHECK_EQ(*get<std::unique_ptr<int>>(c), 5);
}

TEST(AssignedToItself) {
    V a(kLong);
    V& same = a;
    a = same;
    CHECK_EQ(get<std::string>(a), kLong);
    a.emplace<std::string>(get<std::string>(a));
    CHECK_EQ(get<std::string>(a), kLong);
}
