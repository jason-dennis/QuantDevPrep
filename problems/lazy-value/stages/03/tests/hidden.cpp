#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "lazy_value.h"
#include "test.h"

namespace {
// Joins in its destructor, like std::jthread, which is not in every standard library yet.
class Thread {
public:
    template <class Function>
    explicit Thread(Function function) : thread_(std::move(function)) {}
    Thread(Thread&&) noexcept = default;
    ~Thread() {
        if (thread_.joinable()) thread_.join();
    }
    void join() { thread_.join(); }

private:
    std::thread thread_;
};
}  // namespace

namespace {
struct Speaks {
    explicit Speaks(std::atomic<bool>* c) : created(c) {}
    std::atomic<bool>* created;
    void (*ask)(void*) = nullptr;
    void* argument = nullptr;
    ~Speaks() {
        if (ask) ask(argument);
    }
};
}  // namespace

TEST(TheDestructorMayAsk) {
    std::atomic<bool> flag = true;
    auto create = [&] { return Speaks(&flag); };
    using Lazy = LazyValue<Speaks, decltype(create)>;
    struct Context {
        Lazy* lazy;
        std::atomic<bool>* flag;
    };
    Lazy lazy(create);
    Context context{&lazy, &flag};
    {
        const auto value = lazy.get();
        value->argument = &context;
        value->ask = [](void* p) {
            auto* c = static_cast<Context*>(p);
            *c->flag = c->lazy->is_created();
        };
    }
    lazy.reset();
    CHECK(!flag);
}

TEST(OnlyOneThreadCreates) {
    std::atomic<int> running = 0, calls = 0, mistakes = 0;
    auto create = [&] {
        if (++running != 1) ++mistakes;
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        --running;
        return ++calls;
    };
    LazyValue<int, decltype(create)> table(create);
    std::vector<Thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            if (*table.get() != 1) ++mistakes;
        });
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(calls.load(), 1);
}

TEST(NeverAnOldValue) {
    std::atomic<int> now = 0;  // goes up before each reset
    std::atomic<int> running = 0, mistakes = 0;
    auto create = [&] {
        if (++running != 1) ++mistakes;
        const int value = now;
        std::this_thread::yield();
        --running;
        return value;
    };
    LazyValue<int, decltype(create)> table(create);
    std::atomic<int> finished_resets = 0;
    std::vector<Thread> threads;
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&] {
            while (finished_resets < 1'000) {
                const int before = finished_resets;
                if (*table.get() < before) ++mistakes;
            }
        });
    for (int i = 1; i <= 1'000; ++i) {
        now = i;
        table.reset();
        finished_resets = i;
        if (i % 4 == 0) std::this_thread::yield();
    }
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
}

TEST(ExceptionsAfterAReset) {
    int calls = 0;
    auto create = [&] {
        if (++calls == 2) throw std::runtime_error("no");
        return calls;
    };
    LazyValue<int, decltype(create)> table(create);
    CHECK_EQ(*table.get(), 1);
    table.reset();
    bool thrown = false;
    try {
        table.get();
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    CHECK(thrown);
    CHECK(!table.is_created());
    CHECK_EQ(*table.get(), 3);
}
