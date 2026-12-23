#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "small_task.h"
#include "test.h"

TEST(ShortStringsPointIntoThemselves) {
    std::string result;
    std::vector<Task> tasks;
    for (int i = 0; i < 20; ++i)
        tasks.push_back([text = std::string(1, static_cast<char>('a' + i)), &result] { result += text; });
    for (Task& t : tasks) t();
    CHECK_EQ(result, std::string("abcdefghijklmnopqrst"));
}

namespace {
int alive = 0;
struct Counted {
    Counted() { ++alive; }
    Counted(Counted&&) noexcept { ++alive; }
    Counted(const Counted&) { ++alive; }
    ~Counted() { --alive; }
    void operator()() const {}
};
}  // namespace

TEST(EverythingIsDestroyedOnce) {
    {
        Task a{Counted{}};
        CHECK_EQ(alive, 1);
        Task b = std::move(a);
        CHECK_EQ(alive, 1);
        a = Counted{};
        CHECK_EQ(alive, 2);
        a = std::move(b);
        CHECK_EQ(alive, 1);
        CHECK(static_cast<bool>(a) && !b);
        a = std::move(b);
        CHECK_EQ(alive, 0);
        CHECK(!a);
    }
    CHECK_EQ(alive, 0);
}

TEST(MovedToItself) {
    int calls = 0;
    Task a([&calls, p = std::make_unique<int>(3)] { calls += *p; });
    Task& same = a;
    a = std::move(same);
    CHECK(static_cast<bool>(a));
    a();
    CHECK_EQ(calls, 3);
}

TEST(TheOldFunctionIsDestroyed) {
    const auto shared = std::make_shared<int>(0);
    Task a([shared] {});
    a = Task([] {});
    CHECK_EQ(shared.use_count(), 1);
    a = Task();
    CHECK(!a);
}
