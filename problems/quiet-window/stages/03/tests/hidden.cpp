#include <algorithm>
#include <cstddef>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "night_plan.h"
#include "test.h"

namespace {
Minutes longest_gap(std::vector<std::pair<Minutes, Minutes>> jobs, Minutes length) {
    std::sort(jobs.begin(), jobs.end());
    Minutes best = 0;
    Minutes free_since = 0;
    for (const auto& [start, end] : jobs) {
        if (start < free_since || end > length) return -1;  // not allowed
        best = std::max(best, start - free_since);
        free_since = end;
    }
    return std::max(best, length - free_since);
}
}  // namespace

TEST(TryEveryPossibleMove) {
    std::mt19937 random(4);
    for (int round = 0; round < 400; ++round) {
        std::vector<std::pair<Minutes, Minutes>> jobs;
        Minutes now = 0;
        const std::size_t count = random() % 7;
        for (std::size_t i = 0; i < count; ++i) {
            now += static_cast<Minutes>(random() % 6);
            const Minutes end = now + 1 + static_cast<Minutes>(random() % 6);
            jobs.emplace_back(now, end);
            now = end;
        }
        const Minutes length = now + static_cast<Minutes>(random() % 6);
        NightPlan plan(length);
        for (std::size_t i = 0; i < count; ++i) CHECK(plan.add(std::to_string(i), jobs[i].first, jobs[i].second));
        Minutes best = longest_gap(jobs, length);
        for (std::size_t i = 0; i < count; ++i)
            for (Minutes start = 0; start < length; ++start) {
                auto moved = jobs;
                moved[i] = {start, start + jobs[i].second - jobs[i].first};
                best = std::max(best, longest_gap(moved, length));
            }
        CHECK_EQ(plan.longest_quiet_with_one_move(), best);
        CHECK_EQ(plan.longest_quiet(), longest_gap(jobs, length));
    }
}

TEST(OneMoveWithManyJobs) {
    constexpr int kJobs = 100'000;
    NightPlan plan(10 * kJobs);
    for (int i = 0; i < kJobs; ++i) plan.add(std::to_string(i), 10 * i, 10 * i + (i == 500 ? 3 : 7));
    CHECK_EQ(plan.longest_quiet_with_one_move(), 3 + 3 + 7);
}
