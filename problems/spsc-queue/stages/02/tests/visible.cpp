#include <vector>

#include "spsc_queue.h"
#include "test.h"

TEST(PushAsManyAsFit) {
    SpscQueue<int> q(4);
    std::vector<int> in{1, 2, 3, 4, 5, 6};
    CHECK_EQ(q.push_some(in), 4u);
    CHECK_EQ(q.push_some(in), 0u);
    std::vector<int> out(3);
    CHECK_EQ(q.pop_some(out), 3u);
    CHECK_EQ(out, (std::vector<int>{1, 2, 3}));
    CHECK_EQ(q.push_some(std::span(in).subspan(4)), 2u);
    CHECK_EQ(q.pop_some(out), 3u);
    CHECK_EQ(out, (std::vector<int>{4, 5, 6}));
    CHECK_EQ(q.pop_some(out), 0u);
}

TEST(MixedWithSingleElements) {
    SpscQueue<int> q(4);
    std::vector<int> two{2, 3};
    CHECK(q.try_push(1));
    CHECK_EQ(q.push_some(two), 2u);
    CHECK_EQ(q.try_pop(), 1);
    std::vector<int> out(9);
    CHECK_EQ(q.pop_some(out), 2u);
    CHECK_EQ(out[1], 3);
}
