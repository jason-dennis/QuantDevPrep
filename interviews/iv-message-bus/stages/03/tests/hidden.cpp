#include <atomic>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "bus.h"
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

TEST(Moving) {
    Bus bus;
    std::string seen;
    Subscription a = bus.listen("t", [&](const std::string&) { seen += "a"; });
    Subscription b = bus.listen("t", [&](const std::string&) { seen += "b"; });
    Subscription c = std::move(a);
    CHECK(!a);
    CHECK(c ? true : false);
    CHECK_EQ(bus.publish("t", ""), 2);
    b = std::move(c);
    CHECK_EQ(bus.publish("t", ""), 1);
    Subscription& same = b;
    b = std::move(same);
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(seen, std::string("abaa"));
    b.cancel();
    b.cancel();
    CHECK(!b);
    CHECK_EQ(bus.publish("t", ""), 0);
}

TEST(TheBusIsGone) {
    std::optional<Bus> bus(std::in_place);
    Subscription a = bus->listen("t", [](const std::string&) {});
    Subscription b = bus->listen("t", [](const std::string&) {});
    bus.reset();
    a.cancel();
    CHECK(!a);
}

TEST(CancelFromInside) {
    Bus bus;
    Subscription s;
    int calls = 0;
    s = bus.listen("t", [&](const std::string&) {
        ++calls;
        s.cancel();
    });
    CHECK_EQ(bus.publish("t", ""), 1);
    CHECK_EQ(bus.publish("t", ""), 0);
    CHECK_EQ(calls, 1);
}

TEST(ManyThreadsComeAndGo) {
    Bus bus;
    std::atomic<bool> stop{false};
    Thread sender([&] {
        while (!stop) bus.publish("t", "x");
    });
    std::vector<Thread> threads;
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 150; ++i) {
                auto data = std::make_unique<std::atomic<int>>(0);
                const Subscription s = bus.listen("t", [p = data.get()](const std::string&) { ++*p; });
                // s is destroyed before data.
            }
        });
    for (auto& t : threads) t.join();
    stop = true;
    sender.join();
    CHECK_EQ(bus.publish("t", ""), 0);
}

TEST(TheOldWayStillWorks) {
    Bus bus;
    const int id = bus.subscribe("t", [](const std::string&) {});
    const Subscription s = bus.listen("t", [](const std::string&) {});
    CHECK_EQ(bus.publish("t", ""), 2);
    CHECK(bus.unsubscribe(id));
    CHECK_EQ(bus.publish("t", ""), 1);
}
