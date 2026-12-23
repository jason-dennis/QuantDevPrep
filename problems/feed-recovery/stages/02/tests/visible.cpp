#include <cstdint>
#include <string>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

using Ranges = std::vector<Range>;

TEST(RequestsOfTheExample) {
    int count = 0;
    FeedRecovery feed([&](std::uint64_t, const std::string&) { ++count; }, 10, 50);
    feed.receive(100, 1, "");
    feed.receive(100, 5, "");
    feed.receive(105, 8, "");
    CHECK(feed.requests(109).empty());
    CHECK(feed.requests(110) == (Ranges{{2, 4}}));
    feed.receive(112, 3, "");
    CHECK(feed.requests(115) == (Ranges{{6, 7}}));
    CHECK(feed.missing() == (Ranges{{2, 2}, {4, 4}, {6, 7}}));
    CHECK(feed.requests(160) == (Ranges{{2, 2}, {4, 4}}));
    CHECK(feed.requests(165) == (Ranges{{6, 7}}));
    CHECK_EQ(count, 1);
}

TEST(VeryLargeGap) {
    FeedRecovery feed([](std::uint64_t, const std::string&) {}, 10, 50);
    feed.receive(0, 1'000'000'000'000, "");
    CHECK(feed.requests(10) == (Ranges{{1, 999'999'999'999}}));
}
