#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "feed_recovery.h"
#include "test.h"

// Stores the times of every single number, as simply as possible.
TEST(CompareWithTheRules) {
    std::mt19937_64 random(4);
    for (int round = 0; round < 100; ++round) {
        std::vector<std::uint64_t> delivered;
        FeedRecovery feed([&](std::uint64_t n, const std::string&) { delivered.push_back(n); }, 7, 11);
        std::map<std::uint64_t, Nanos> next_request;
        std::set<std::uint64_t> received;
        Nanos now = 0;
        for (int step = 0; step < 120; ++step) {
            now += static_cast<Nanos>(random() % 4);
            if (random() % 2) {
                const std::uint64_t highest = received.empty() ? 0 : *received.rbegin();
                const std::uint64_t n = random() % 3 ? 1 + random() % (highest + 1) : highest + 1 + random() % 4;
                for (std::uint64_t k = highest + 1; k < n; ++k) next_request[k] = now + 7;
                next_request.erase(n);
                received.insert(n);
                feed.receive(now, n, "");
            } else {
                std::vector<Range> expected;
                for (auto& [n, time] : next_request) {
                    if (time > now) continue;
                    time = now + 11;
                    if (!expected.empty() && expected.back().last + 1 == n) expected.back().last = n;
                    else expected.push_back({n, n});
                }
                CHECK(feed.requests(now) == expected);
            }
            std::vector<Range> missing;
            for (const auto& [n, time] : next_request) {
                if (!missing.empty() && missing.back().last + 1 == n) missing.back().last = n;
                else missing.push_back({n, n});
            }
            CHECK(feed.missing() == missing);
            std::uint64_t complete = 0;
            while (received.contains(complete + 1)) ++complete;
            CHECK_EQ(delivered.size(), complete);
        }
    }
}
