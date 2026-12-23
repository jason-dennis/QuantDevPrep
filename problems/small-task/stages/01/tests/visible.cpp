#include <functional>
#include <memory>

#include "small_task.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    int sum = 0;
    Task task([&sum] { sum += 5; });
    CHECK(static_cast<bool>(task));
    task();
    task();
    CHECK_EQ(sum, 10);
    Task empty;
    CHECK(!empty);
    bool thrown = false;
    try {
        empty();
    } catch (const std::bad_function_call&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(OnlyMovable) {
    int result = 0;
    Task task([p = std::make_unique<int>(7), &result] { result = *p; });
    task();
    CHECK_EQ(result, 7);
}
