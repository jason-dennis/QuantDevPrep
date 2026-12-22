#include "night_plan.h"
#include "test.h"

TEST(MoveTheExample) {
    NightPlan plan(100);
    plan.add("a", 5, 30);
    plan.add("b", 60, 70);
    plan.add("c", 85, 90);
    CHECK_EQ(plan.longest_quiet_with_one_move(), 55);
    CHECK_EQ(plan.longest_quiet(1), 45);
}

TEST(NoOtherGapIsLongEnough) {
    NightPlan plan(30);
    plan.add("a", 5, 20);
    CHECK_EQ(plan.longest_quiet_with_one_move(), 15);
    CHECK_EQ(NightPlan(8).longest_quiet_with_one_move(), 8);
}
