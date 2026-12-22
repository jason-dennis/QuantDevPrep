#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "test.h"
#include "throttle.h"

TEST(BadLimitsFailEarly) {
    int rejected = 0;
    for (const auto& [a, b] : {std::pair{Limit{0, 1}, Limit{1, 1}}, std::pair{Limit{1, 1}, Limit{0, 1}},
                               std::pair{Limit{1, 1}, Limit{1, 0}}}) {
        try {
            SessionThrottle t(a, b);
        } catch (const std::invalid_argument&) {
            ++rejected;
        }
    }
    CHECK_EQ(rejected, 3);
}

TEST(SameAsCountingEveryMessage) {
    std::mt19937 rng(2);
    for (int round = 0; round < 30; ++round) {
        const Limit session{1 + rng() % 8, 1 + static_cast<Nanos>(rng() % 50)};
        const Limit client{1 + rng() % 4, 1 + static_cast<Nanos>(rng() % 50)};
        SessionThrottle t(session, client);
        std::vector<std::pair<ClientId, Nanos>> sent;
        Nanos now = 0;
        for (int i = 0; i < 500; ++i) {
            now += static_cast<Nanos>(rng() % 5);
            const ClientId id = rng() % 4;
            std::size_t all = 0;
            std::size_t own = 0;
            for (const auto& [who, when] : sent) {
                if (when > now - session.window) ++all;
                if (who == id && when > now - client.window) ++own;
            }
            const bool expected = all < session.count && own < client.count;
            CHECK_EQ(t.allow(id, now), expected);
            if (expected) sent.emplace_back(id, now);
        }
    }
}
