#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "small_task.h"
#include "test.h"

TEST(TasksInAVector) {
    std::vector<Task> tasks;
    int sum = 0;
    for (int i = 1; i <= 100; ++i) tasks.push_back([&sum, i] { sum += i; });
    for (Task& t : tasks) t();
    CHECK_EQ(sum, 5'050);
    Task a = std::move(tasks[0]);
    CHECK(!tasks[0]);
    a();
    CHECK_EQ(sum, 5'051);
}

TEST(TheRightProperties) {
    CHECK(std::is_nothrow_move_constructible_v<Task>);
    CHECK(std::is_nothrow_move_assignable_v<Task>);
    CHECK(!std::is_copy_constructible_v<Task>);
    CHECK(!std::is_copy_assignable_v<Task>);
}
