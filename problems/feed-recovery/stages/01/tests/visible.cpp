#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

using Ranges = std::vector<Range>;

TEST(ExampleFromTheDescription) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t number, const std::string& m) { got += std::to_string(number) + m; });
    feed.receive(1, "a");
    CHECK_EQ(got, std::string("1a"));
    feed.receive(4, "d");
    feed.receive(2, "b");
    CHECK_EQ(got, std::string("1a2b"));
    feed.receive(7, "g");
    CHECK(feed.missing() == (Ranges{{3, 3}, {5, 6}}));
    feed.receive(3, "c");
    feed.receive(3, "x");
    CHECK_EQ(got, std::string("1a2b3c4d"));
    CHECK(feed.missing() == (Ranges{{5, 6}}));
}
