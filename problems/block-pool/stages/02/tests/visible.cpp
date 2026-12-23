#include <memory>
#include <string>

#include "block_pool.h"
#include "test.h"

TEST(ObjectsOfTheExample) {
    ObjectPool<std::string> pool(1);
    {
        auto a = pool.create(3, 'x');
        CHECK_EQ(*a, std::string("xxx"));
        CHECK_EQ(pool.free_count(), 0u);
        CHECK(pool.create("full") == nullptr);
    }
    CHECK_EQ(pool.free_count(), 1u);
}

TEST(ArgumentsThatCanOnlyBeMoved) {
    struct Holder {
        explicit Holder(std::unique_ptr<int> v) : value(std::move(v)) {}
        std::unique_ptr<int> value;
    };
    ObjectPool<Holder> pool(3);
    const auto h = pool.create(std::make_unique<int>(7));
    CHECK_EQ(*h->value, 7);
}
