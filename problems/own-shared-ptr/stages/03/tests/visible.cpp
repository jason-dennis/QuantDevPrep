#include <atomic>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "shared_ptr.h"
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

TEST(MakeOne) {
    const auto p = make_shared_ptr<std::string>(3, 'x');
    CHECK_EQ(*p, std::string("xxx"));
    CHECK_EQ(p.use_count(), 1);
    WeakPtr<std::string> w = p;
    CHECK_EQ(w.lock().use_count(), 2);
}

TEST(ManyThreadsCopy) {
    const auto p = make_shared_ptr<int>(5);
    std::atomic<int> mistakes = 0;
    std::vector<Thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([p, &mistakes] {
            for (int i = 0; i < 20'000; ++i) {
                const SharedPtr<int> copy = p;
                const WeakPtr<int> weak = copy;
                if (*weak.lock() != 5) ++mistakes;
            }
        });
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(p.use_count(), 1);
}
