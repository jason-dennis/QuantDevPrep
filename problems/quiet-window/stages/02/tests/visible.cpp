#include "night_plan.h"
#include "test.h"

TEST(ShiftTheExample) {
    NightPlan plan(100);
    plan.add("backup", 10, 30);
    plan.add("report", 30, 40);
    plan.add("mail", 80, 90);
    CHECK_EQ(plan.longest_quiet(), 40);
    CHECK_EQ(plan.longest_quiet(1), 50);
    CHECK_EQ(plan.longest_quiet(2), 50);
    CHECK_EQ(plan.longest_quiet(3), 60);
    CHECK_EQ(plan.longest_quiet(1'000), 60);
}

TEST(ShiftNothing) {
    const NightPlan plan(30);
    CHECK_EQ(plan.longest_quiet(0), 30);
    CHECK_EQ(plan.longest_quiet(5), 30);
}
