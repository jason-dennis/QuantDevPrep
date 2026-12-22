#include <string>

#include "night_plan.h"
#include "test.h"

TEST(JobsThatDoNotFit) {
    NightPlan plan(100);
    CHECK(plan.add("a", 40, 60));
    CHECK(!plan.add("a", 0, 10));
    CHECK(!plan.add("b", -1, 10));
    CHECK(!plan.add("b", 90, 101));
    CHECK(!plan.add("b", 10, 10));
    CHECK(!plan.add("b", 20, 10));
    CHECK(!plan.add("b", 30, 41));
    CHECK(!plan.add("b", 59, 70));
    CHECK(!plan.add("b", 45, 50));
    CHECK(!plan.add("b", 30, 70));
    CHECK(!plan.add("b", 40, 60));
    CHECK(!plan.remove("b"));
    CHECK(plan.add("b", 60, 100));
    CHECK(plan.add("c", 0, 40));
    CHECK_EQ(plan.longest_quiet(), 0);
}

TEST(NameAndTimeCanBeUsedAgain) {
    NightPlan plan(50);
    CHECK(plan.add("a", 10, 20));
    CHECK(plan.remove("a"));
    CHECK(plan.add("a", 5, 45));
    CHECK_EQ(plan.longest_quiet(), 5);
}

TEST(ManyJobs) {
    constexpr int kJobs = 100'000;
    NightPlan plan(10 * kJobs);
    for (int i = kJobs - 1; i >= 0; --i) CHECK(plan.add(std::to_string(i), 10 * i, 10 * i + 5));
    for (int i = 0; i < kJobs; ++i) CHECK(!plan.add("x", 10 * i + 4, 10 * i + 6));
    CHECK_EQ(plan.longest_quiet(), 5);
    for (int i = 0; i < kJobs; ++i)
        if (i != 7) CHECK(plan.remove(std::to_string(i)));
    CHECK_EQ(plan.longest_quiet(), 10 * kJobs - 75);
}
