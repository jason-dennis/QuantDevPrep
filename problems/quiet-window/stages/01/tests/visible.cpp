#include "night_plan.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    NightPlan plan(100);
    CHECK_EQ(plan.longest_quiet(), 100);
    CHECK(plan.add("backup", 10, 30));
    CHECK(plan.add("report", 30, 40));
    CHECK(!plan.add("index", 35, 50));
    CHECK(plan.add("mail", 80, 90));
    CHECK_EQ(plan.longest_quiet(), 40);
    CHECK(plan.remove("report"));
    CHECK(!plan.remove("report"));
    CHECK_EQ(plan.longest_quiet(), 50);
}
