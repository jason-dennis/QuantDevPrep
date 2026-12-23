#include <cstdint>
#include <string>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

using Ranges = std::vector<Range>;

TEST(GiveUpAndContinue) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t n, const std::string& m) { got += std::to_string(n) + m; }, 10, 50, 2,
                      [&](std::uint64_t n, const std::string& s) { got += "[" + std::to_string(n) + s + "]"; });
    feed.receive(0, 1, "a");
    feed.receive(0, 3, "c");
    feed.receive(0, 5, "e");
    CHECK(!feed.needs_snapshot());
    feed.receive(0, 6, "f");
    CHECK(feed.needs_snapshot());
    CHECK(feed.missing().empty() && feed.requests(1'000).empty());
    feed.receive(1, 2, "b");
    CHECK(!feed.snapshot(0, "old"));
    CHECK(feed.snapshot(6, "state"));
    CHECK(!feed.needs_snapshot());
    feed.receive(2, 7, "g");
    CHECK_EQ(got, std::string("1a[6state]7g"));
}

TEST(SnapshotInTheMiddleOfAGap) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t n, const std::string&) { got += std::to_string(n) + " "; }, 10, 50);
    feed.receive(100, 5, "");
    feed.receive(103, 9, "");
    CHECK(feed.snapshot(2, ""));
    CHECK(feed.missing() == (Ranges{{3, 4}, {6, 8}}));
    CHECK(feed.requests(110) == (Ranges{{3, 4}}));
    CHECK(feed.snapshot(4, ""));
    CHECK_EQ(got, std::string("5 "));
    CHECK(feed.requests(113) == (Ranges{{6, 8}}));
    CHECK(feed.snapshot(20, ""));
    CHECK(feed.missing().empty());
}
