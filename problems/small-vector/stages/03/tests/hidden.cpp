#include <memory>
#include <random>
#include <vector>

#include "small_vector.h"
#include "test.h"

TEST(SameAsStdVector) {
    std::mt19937 rng(5);
    for (int round = 0; round < 100; ++round) {
        SmallVector<int, 4> v;
        std::vector<int> expected;
        for (int i = 0; i < 200; ++i) {
            const auto what = rng() % 10;
            const std::size_t at = rng() % (expected.size() + 1);
            if (what < 5) {
                v.insert(at, i);
                expected.insert(expected.begin() + static_cast<long>(at), i);
            } else if (what < 9 && at < expected.size()) {
                v.erase(at);
                expected.erase(expected.begin() + static_cast<long>(at));
            } else {
                v.shrink_to_fit();
                CHECK_EQ(v.is_inline(), expected.size() <= 4);
            }
            CHECK_EQ(std::vector<int>(v.begin(), v.end()), expected);
        }
    }
}

TEST(MoveOnlyElementsInTheMiddle) {
    SmallVector<std::unique_ptr<int>, 2> v;
    for (int i = 0; i < 6; ++i) v.insert(0, std::make_unique<int>(i));
    v.erase(5);
    v.erase(0);
    v.shrink_to_fit();
    CHECK_EQ(v.size(), 4u);
    CHECK_EQ(*v[0], 4);
    CHECK_EQ(*v[3], 1);
}

TEST(ReserveNeverShrinks) {
    SmallVector<int, 4> v;
    v.reserve(2);
    CHECK(v.is_inline());
    CHECK_EQ(v.capacity(), 4u);
    v.shrink_to_fit();
    CHECK(v.is_inline());
}
