#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "block_pool.h"
#include "test.h"

TEST(GrowLikeTheExample) {
    BlockPool pool(24, 2, true);
    pool.allocate();
    pool.allocate();
    CHECK_EQ(pool.capacity(), 2u);
    void* c = pool.allocate();
    CHECK(c != nullptr);
    CHECK_EQ(pool.capacity(), 4u);
    CHECK_EQ(pool.free_count(), 1u);
    pool.deallocate(c);
    CHECK(pool.allocate() == c);
    CHECK_EQ(pool.capacity(), 4u);
}

TEST(ObjectsStayWhereTheyAre) {
    ObjectPool<std::string> pool(0, true);
    std::vector<ObjectPool<std::string>::Pointer> all;
    for (int i = 0; i < 1'000; ++i) all.push_back(pool.create(std::to_string(i) + " is a long text for a string"));
    for (int i = 0; i < 1'000; ++i)
        CHECK_EQ(*all[static_cast<std::size_t>(i)], std::to_string(i) + " is a long text for a string");
    CHECK_EQ(pool.free_count(), 24u);
}
