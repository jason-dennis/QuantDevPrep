#include <memory>
#include <stdexcept>
#include <type_traits>

#include "lazy_value.h"
#include "test.h"

TEST(TryAgainAfterAnException) {
    int calls = 0;
    auto create = [&] {
        if (++calls < 3) throw std::runtime_error("not yet");
        return calls;
    };
    LazyValue<int, decltype(create)> value(create);
    for (int i = 0; i < 2; ++i) {
        bool thrown = false;
        try {
            value.get();
        } catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
        CHECK(!value.is_created());
    }
    CHECK_EQ(value.get(), 3);
    CHECK_EQ(value.get(), 3);
}

namespace {
int alive = 0;
struct Counted {
    explicit Counted(int) { ++alive; }
    Counted(Counted&&) noexcept { ++alive; }
    ~Counted() { --alive; }
};
}  // namespace

TEST(DestroyedOnlyIfCreated) {
    const auto create = [] { return Counted(1); };
    {
        LazyValue<Counted, decltype(create)> never(create);
        LazyValue<Counted, decltype(create)> once(create);
        CHECK_EQ(alive, 0);
        once.get();
        CHECK_EQ(alive, 1);
        CHECK(&once.get() == &once.get());
    }
    CHECK_EQ(alive, 0);
}

TEST(MoveOnly) {
    auto create = [] { return std::make_unique<int>(4); };
    using Lazy = LazyValue<std::unique_ptr<int>, decltype(create)>;
    Lazy value(create);
    CHECK_EQ(*value.get(), 4);
    CHECK(!std::is_copy_constructible_v<Lazy>);
    CHECK(!std::is_move_constructible_v<Lazy>);
}
