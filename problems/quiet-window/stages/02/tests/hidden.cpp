#include <algorithm>
#include <cstddef>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "night_plan.h"
#include "test.h"

TEST(CompareWithAllGroupsOfGaps) {
    std::mt19937 random(2);
    for (int round = 0; round < 500; ++round) {
        std::vector<Minutes> gaps;
        Minutes now = 0;
        std::vector<std::pair<Minutes, Minutes>> jobs;
        const std::size_t count = random() % 12;
        for (std::size_t i = 0; i < count; ++i) {
            gaps.push_back(static_cast<Minutes>(random() % 10));
            now += gaps.back();
            const Minutes end = now + 1 + static_cast<Minutes>(random() % 10);
            jobs.emplace_back(now, end);
            now = end;
        }
        gaps.push_back(static_cast<Minutes>(random() % 10));
        now += gaps.back();
        NightPlan plan(now);
        for (std::size_t i = 0; i < count; ++i) CHECK(plan.add(std::to_string(i), jobs[i].first, jobs[i].second));
        for (std::size_t shifts = 0; shifts < count + 2; ++shifts) {
            Minutes best = 0;
            for (std::size_t first = 0; first < gaps.size(); ++first) {
                Minutes sum = 0;
                for (std::size_t i = first; i < gaps.size() && i <= first + shifts; ++i) sum += gaps[i];
                best = std::max(best, sum);
            }
            CHECK_EQ(plan.longest_quiet(shifts), best);
        }
    }
}

TEST(ManyShifts) {
    constexpr int kJobs = 100'000;
    NightPlan plan(10 * kJobs);
    for (int i = 0; i < kJobs; ++i) plan.add(std::to_string(i), 10 * i, 10 * i + 7);
    CHECK_EQ(plan.longest_quiet(kJobs / 2), 3 * (kJobs / 2 + 1));
    CHECK_EQ(plan.longest_quiet(std::numeric_limits<std::size_t>::max()), 3 * kJobs);
}
