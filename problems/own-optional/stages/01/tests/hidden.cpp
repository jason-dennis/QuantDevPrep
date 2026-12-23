#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#include "optional.h"
#include "test.h"

namespace {
int alive = 0;
struct Counted {
    explicit Counted(int v) : value(v) {
        if (v < 0) throw std::runtime_error("negative");
        ++alive;
    }
    Counted(const Counted& o) : value(o.value) { ++alive; }
    ~Counted() { --alive; }
    int value;
};
}  // namespace

TEST(CreatedAndDestroyedOnce) {
    {
        Optional<Counted> box;
        CHECK_EQ(alive, 0);
        box.emplace(1);
        CHECK_EQ(box.emplace(2).value, 2);
        CHECK_EQ(alive, 1);
        box.reset();
        box.reset();
        CHECK_EQ(alive, 0);
        box.emplace(3);
    }
    CHECK_EQ(alive, 0);
}

TEST(AConstructorThatThrows) {
    Optional<Counted> box;
    box.emplace(1);
    bool thrown = false;
    try {
        box.emplace(-1);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK(!box.has_value());
    CHECK_EQ(alive, 0);
}

TEST(ConstAndMoveOnly) {
    Optional<std::unique_ptr<int>> box(std::make_unique<int>(5));
    CHECK_EQ(**box, 5);
    const std::unique_ptr<int> taken = std::move(*box);
    CHECK(box.has_value());
    const Optional<std::string> fixed(std::string("abc"));
    CHECK((std::is_same_v<decltype(*fixed), const std::string&>));
    CHECK((std::is_same_v<decltype(fixed.value()), const std::string&>));
    CHECK_EQ(fixed->size(), 3u);
    CHECK(!(std::is_convertible_v<Optional<int>, bool>));
}
