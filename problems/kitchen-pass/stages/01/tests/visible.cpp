#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "kitchen_pass.h"
#include "test.h"

using namespace std::chrono_literals;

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

TEST(ExampleFromTheDescription) {
    KitchenPass<std::string> pass(2);
    std::atomic<bool> finished = false;
    Thread cook([&] {
        pass.push("soup");
        pass.push("fish");
        pass.push("cake");
        finished = true;
    });
    std::this_thread::sleep_for(30ms);
    CHECK(!finished);
    CHECK_EQ(pass.size(), 2u);
    CHECK_EQ(pass.pop(), std::string("soup"));
    CHECK_EQ(pass.pop(), std::string("fish"));
    CHECK_EQ(pass.pop(), std::string("cake"));
    CHECK_EQ(pass.size(), 0u);
}

TEST(AWaiterWaits) {
    KitchenPass<std::unique_ptr<int>> pass(1);
    std::atomic<int> got = 0;
    Thread waiter([&] { got = *pass.pop(); });
    std::this_thread::sleep_for(20ms);
    CHECK_EQ(got.load(), 0);
    pass.push(std::make_unique<int>(5));
    waiter.join();
    CHECK_EQ(got.load(), 5);
}
