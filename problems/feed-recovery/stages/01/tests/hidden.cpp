#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

TEST(TheFirstTextCounts) {
    std::string got;
    FeedRecovery feed([&](std::uint64_t, const std::string& m) { got += m; });
    feed.receive(2, "b");
    feed.receive(2, "x");
    CHECK(feed.missing() == (std::vector<Range>{{1, 1}}));
    feed.receive(1, "a");
    feed.receive(1, "y");
    CHECK_EQ(got, std::string("ab"));
    CHECK(feed.missing().empty());
}

TEST(EveryOrder) {
    std::vector<std::uint64_t> order{1, 2, 3, 4, 5, 6};
    do {
        std::vector<std::uint64_t> got;
        FeedRecovery feed([&](std::uint64_t n, const std::string& m) {
            CHECK_EQ(m, std::to_string(n));
            got.push_back(n);
        });
        std::vector<bool> seen(8);
        for (const std::uint64_t n : order) {
            feed.receive(n, std::to_string(n));
            seen[n] = true;
            std::size_t complete = 0;
            while (seen[complete + 1]) ++complete;
            CHECK_EQ(got.size(), complete);
            std::size_t missing = 0;
            for (const Range& r : feed.missing()) missing += r.last - r.first + 1;
            const auto highest = *std::max_element(order.begin(), std::find(order.begin(), order.end(), n) + 1);
            CHECK_EQ(missing, highest - static_cast<std::size_t>(std::count(seen.begin(), seen.end(), true)));
        }
        CHECK(std::is_sorted(got.begin(), got.end()));
    } while (std::next_permutation(order.begin(), order.end()));
}

TEST(ManyMessages) {
    std::uint64_t count = 0;
    FeedRecovery feed([&](std::uint64_t, const std::string&) { ++count; });
    for (std::uint64_t i = 300'000; i > 1; --i) feed.receive(i, "x");
    CHECK_EQ(count, 0u);
    feed.receive(1, "x");
    CHECK_EQ(count, 300'000u);
}
