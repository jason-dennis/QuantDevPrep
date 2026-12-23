#include <cstdint>
#include <string>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

using Ranges = std::vector<Range>;

TEST(NewGapAfterASnapshot) {
    int count = 0;
    FeedRecovery feed([&](std::uint64_t, const std::string&) { ++count; }, 10, 50, 1);
    feed.receive(0, 100, "");
    feed.receive(0, 200, "");
    CHECK(feed.needs_snapshot());
    CHECK(feed.snapshot(300, ""));
    feed.receive(500, 303, "");
    CHECK(feed.missing() == (Ranges{{301, 302}}));
    CHECK(feed.requests(509).empty());
    CHECK(feed.requests(510) == (Ranges{{301, 302}}));
    feed.receive(511, 302, "");
    CHECK(feed.needs_snapshot());
    CHECK_EQ(count, 0);
}

TEST(SnapshotBeforeTheLargestNumber) {
    FeedRecovery feed([](std::uint64_t, const std::string&) {}, 10, 50, 2);
    feed.receive(0, 50, "");
    feed.receive(0, 60, "");
    feed.receive(0, 70, "");
    CHECK(feed.needs_snapshot());
    // We gave up, so 50, 60 and 70 are forgotten and can come again.
    CHECK(feed.snapshot(40, ""));
    CHECK(feed.missing().empty());
    feed.receive(5, 50, "");
    CHECK(feed.missing() == (Ranges{{41, 49}}));
    CHECK(feed.requests(15) == (Ranges{{41, 49}}));
}

TEST(OldSnapshots) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t, const std::string& m) { got += m; }, 10, 50, 5,
                      [&](std::uint64_t, const std::string& s) { got += s; });
    feed.receive(0, 1, "a");
    feed.receive(0, 2, "b");
    CHECK(!feed.snapshot(1, "S"));
    CHECK(!feed.snapshot(2, "S"));
    CHECK(feed.snapshot(3, "S"));
    CHECK(!feed.snapshot(3, "S"));
    feed.receive(0, 3, "c");
    feed.receive(0, 4, "d");
    CHECK_EQ(got, std::string("abSd"));
}

TEST(LimitZero) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t, const std::string& m) { got += m; }, 10, 50, 0);
    feed.receive(0, 1, "a");
    feed.receive(0, 2, "b");
    CHECK(!feed.needs_snapshot());
    feed.receive(0, 4, "d");
    CHECK(feed.needs_snapshot());
    CHECK_EQ(got, std::string("ab"));
}
