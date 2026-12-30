#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "bus.h"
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

TEST(UnsubscribeWaits) {
    Bus bus;
    std::atomic<bool> inside{false}, go{false}, finished{false}, returned{false};
    const int id = bus.subscribe("t", [&](const std::string&) {
        inside = true;
        while (!go) std::this_thread::sleep_for(1ms);
        std::this_thread::sleep_for(20ms);
        finished = true;
    });
    Thread sender([&] { bus.publish("t", ""); });
    while (!inside) std::this_thread::sleep_for(1ms);
    bool was_finished = false;
    Thread leaver([&] {
        bus.unsubscribe(id);
        was_finished = finished;
        returned = true;
    });
    std::this_thread::sleep_for(20ms);
    CHECK(!returned);
    // Others can still use the bus.
    CHECK_EQ(bus.publish("other", ""), 0);
    bus.subscribe("other", [](const std::string&) {});
    CHECK_EQ(bus.publish("other", ""), 1);
    go = true;
    leaver.join();
    sender.join();
    CHECK(was_finished);
}

TEST(TheDataCanBeDeleted) {
    Bus bus;
    std::atomic<bool> stop{false};
    std::vector<Thread> senders;
    for (int t = 0; t < 3; ++t)
        senders.emplace_back([&] {
            while (!stop) bus.publish("t", "x");
        });
    for (int i = 0; i < 300; ++i) {
        auto data = std::make_unique<std::atomic<int>>(0);
        const int id = bus.subscribe("t", [p = data.get()](const std::string&) { ++*p; });
        if (i % 3 == 0) std::this_thread::yield();
        CHECK(bus.unsubscribe(id));
        data.reset();
    }
    stop = true;
    for (auto& t : senders) t.join();
}

TEST(YourselfFromInside) {
    Bus bus;
    std::atomic<int> id{0}, calls{0};
    id = bus.subscribe("t", [&](const std::string&) {
        ++calls;
        bus.unsubscribe(id);
    });
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(bus.publish("t", ""), 0);
    CHECK_EQ(calls.load(), 1);
}

TEST(TwoCallsAtTheSameTime) {
    Bus bus;
    std::atomic<int> inside{0};
    bus.subscribe("t", [&](const std::string&) {
        ++inside;
        // Both threads have to be here together, or this never ends.
        while (inside < 2) std::this_thread::sleep_for(1ms);
    });
    Thread a([&] { bus.publish("t", ""); });
    Thread b([&] { bus.publish("t", ""); });
    a.join();
    b.join();
    CHECK_EQ(inside.load(), 2);
}

TEST(AnExceptionInAHandler) {
    Bus bus;
    const int id = bus.subscribe("t", [](const std::string&) { throw std::runtime_error("no"); });
    bool caught = false;
    try {
        bus.publish("t", "");
    } catch (const std::runtime_error&) {
        caught = true;
    }
    CHECK(caught);
    // From another thread, which would have to wait
    Thread([&] { bus.unsubscribe(id); }).join();
    CHECK(!bus.unsubscribe(id));
    CHECK_EQ(bus.publish("t", ""), 0);
}
