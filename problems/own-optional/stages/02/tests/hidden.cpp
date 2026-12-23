#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "optional.h"
#include "test.h"

namespace {
std::string events;
struct Spy {
    Spy() = default;
    Spy(const Spy&) { events += "copy "; }
    Spy(Spy&&) noexcept { events += "move "; }
    Spy& operator=(const Spy&) {
        events += "copy= ";
        return *this;
    }
    Spy& operator=(Spy&&) {
        events += "move= ";
        return *this;
    }
    ~Spy() { events += "gone "; }
};
std::string take() { return std::exchange(events, ""); }
}  // namespace

TEST(FourCases) {
    Optional<Spy> full, empty;
    full.emplace();
    Optional<Spy> target;
    take();
    target = empty;
    CHECK_EQ(take(), std::string(""));
    target = full;
    CHECK_EQ(take(), std::string("copy "));
    target = full;
    CHECK_EQ(take(), std::string("copy= "));
    target = std::move(full);
    CHECK_EQ(take(), std::string("move= "));
    CHECK(full.has_value());
    target = empty;
    CHECK_EQ(take(), std::string("gone "));
    target = std::move(full);
    CHECK_EQ(take(), std::string("move "));
    const Optional<Spy> copy = target;
    CHECK_EQ(take(), std::string("copy "));
    CHECK(copy.has_value());
}

TEST(Noexcept) {
    CHECK(std::is_nothrow_move_constructible_v<Optional<Spy>>);
    CHECK(!std::is_nothrow_move_assignable_v<Optional<Spy>>);
    CHECK(std::is_nothrow_move_assignable_v<Optional<std::string>>);
}

TEST(MoveOnlyAndNested) {
    Optional<std::unique_ptr<int>> a(std::make_unique<int>(1));
    Optional<std::unique_ptr<int>> b = std::move(a);
    CHECK_EQ(**b, 1);
    CHECK(a.has_value() && *a == nullptr);
    a = std::move(b);
    CHECK_EQ(**a, 1);
    Optional<Optional<int>> outer;
    outer.emplace();
    CHECK(outer.has_value() && !outer->has_value());
    outer = Optional<int>(4);
    CHECK_EQ(**outer, 4);
}

namespace {
struct Angry {
    Angry() = default;
    Angry(const Angry&) { throw std::runtime_error("no"); }
    Angry& operator=(const Angry&) { throw std::runtime_error("no"); }
};
}  // namespace

TEST(Exceptions) {
    Optional<Angry> source, empty, full;
    source.emplace();
    full.emplace();
    for (Optional<Angry>* target : {&empty, &full}) {
        const bool before = target->has_value();
        bool thrown = false;
        try {
            *target = source;
        } catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
        CHECK_EQ(target->has_value(), before);
    }
}

TEST(AssignedToItself) {
    Optional<std::string> a = std::string("a text that is too long for the small buffer");
    Optional<std::string>& same = a;
    a = same;
    CHECK_EQ(a->size(), 44u);
}
