#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "block_pool.h"
#include "test.h"

namespace {
int alive = 0;

struct Counted {
    explicit Counted(int v) : value(v) {
        if (v < 0) throw std::runtime_error("negative");
        ++alive;
    }
    ~Counted() { --alive; }
    Counted(const Counted&) = delete;
    int value;
};
}  // namespace

TEST(AConstructorThatThrows) {
    ObjectPool<Counted> pool(2);
    const auto first = pool.create(1);
    for (int i = 0; i < 5; ++i) {
        bool thrown = false;
        try {
            pool.create(-1);
        } catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
        CHECK_EQ(pool.free_count(), 1u);
    }
    CHECK_EQ(alive, 1);
}

TEST(PointersCanBeMoved) {
    ObjectPool<Counted> pool(3);
    {
        ObjectPool<Counted>::Pointer kept;
        std::vector<ObjectPool<Counted>::Pointer> all;
        for (int i = 0; i < 3; ++i) all.push_back(pool.create(i));
        CHECK_EQ(alive, 3);
        kept = std::move(all[1]);
        all.clear();
        CHECK_EQ(alive, 1);
        CHECK_EQ(kept->value, 1);
        kept = pool.create(9);
        CHECK_EQ(alive, 1);
        CHECK_EQ(pool.free_count(), 2u);
        kept.reset();
    }
    CHECK_EQ(alive, 0);
    CHECK_EQ(pool.free_count(), 3u);
}

TEST(SmallObjects) {
    ObjectPool<char> pool(100);
    std::vector<ObjectPool<char>::Pointer> all;
    for (int i = 0; i < 100; ++i) all.push_back(pool.create(static_cast<char>(i)));
    for (int i = 0; i < 100; i += 2) all[static_cast<std::size_t>(i)].reset();
    for (int i = 1; i < 100; i += 2) CHECK_EQ(static_cast<int>(*all[static_cast<std::size_t>(i)]), i);
}
