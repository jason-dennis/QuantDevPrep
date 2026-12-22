#include <memory>
#include <string>
#include <utility>

#include "small_vector.h"
#include "test.h"

TEST(MovesToTheHeapWhenFull) {
    SmallVector<std::string, 2> v;
    CHECK(v.is_inline());
    v.push_back("a");
    v.push_back("b");
    CHECK(v.is_inline());
    CHECK_EQ(v.capacity(), 2u);
    v.push_back("c");
    CHECK(!v.is_inline());
    CHECK_EQ(v.capacity(), 4u);
    CHECK_EQ(v.size(), 3u);
    std::string all;
    for (const std::string& s : v) all += s;
    CHECK_EQ(all, "abc");
}

TEST(MoveOnlyElements) {
    SmallVector<std::unique_ptr<int>, 1> v;
    for (int i = 0; i < 5; ++i) v.push_back(std::make_unique<int>(i));
    CHECK_EQ(*v[4], 4);
    v.pop_back();
    CHECK_EQ(v.size(), 4u);
}

TEST(ElementsAreDestroyed) {
    const auto shared = std::make_shared<int>(1);
    {
        SmallVector<std::shared_ptr<int>, 2> v;
        for (int i = 0; i < 5; ++i) v.push_back(shared);
        CHECK_EQ(shared.use_count(), 6);
        v.pop_back();
        CHECK_EQ(shared.use_count(), 5);
        v.clear();
        CHECK_EQ(shared.use_count(), 1);
        v.push_back(shared);
    }
    CHECK_EQ(shared.use_count(), 1);
}
