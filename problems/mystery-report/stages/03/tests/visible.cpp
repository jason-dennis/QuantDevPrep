#include <vector>

#include "report.h"
#include "test.h"

using List = std::vector<WaitTracker::Finished>;

TEST(OnePriceAfterTheOther) {
    WaitTracker tracker;
    CHECK_EQ(tracker.longest(), -1);
    CHECK(tracker.add(5).empty());
    CHECK(tracker.add(1).empty());
    CHECK_EQ(tracker.waiting(), 2u);
    CHECK(tracker.add(2) == (List{{1, 1}}));
    CHECK_EQ(tracker.longest(), 1);
    CHECK(tracker.add(9) == (List{{2, 1}, {0, 3}}));
    CHECK_EQ(tracker.longest(), 3);
    CHECK_EQ(tracker.waiting(), 1u);
}
