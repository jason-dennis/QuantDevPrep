#include <atomic>
#include <cstdint>
#include <memory>
#include <random>
#include <thread>
#include <utility>
#include <vector>

#include "price_screen.h"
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

TEST(CompareInOneThread) {
    std::mt19937 random(4);
    for (int round = 0; round < 300; ++round) {
        Broadcast<int, 5> channel;
        int published = 0;
        for (int i = 0; i < round % 13; ++i) channel.publish(published++);
        Broadcast<int, 5>::Reader r(channel);
        int next = published;
        std::uint64_t lost = 0;
        for (int step = 0; step < 100; ++step) {
            if (random() % 3) {
                channel.publish(published++);
                continue;
            }
            if (published - next > 5) {
                lost += static_cast<std::uint64_t>(published - 5 - next);
                next = published - 5;
            }
            int m = -1;
            CHECK_EQ(r.read(m), next < published);
            CHECK_EQ(m, next < published ? next : -1);
            if (next < published) ++next;
            CHECK_EQ(r.lost(), lost);
        }
    }
}

TEST(OnlyOnePlace) {
    Broadcast<long, 1> channel;
    Broadcast<long, 1>::Reader r(channel);
    long m = 0;
    CHECK(!r.read(m));
    channel.publish(7);
    channel.publish(8);
    CHECK(r.read(m));
    CHECK_EQ(m, 8);
    CHECK_EQ(r.lost(), 1u);
    CHECK(!r.read(m));
}

TEST(FastAndSlowReaders) {
    struct Message {
        std::uint64_t a, b, c, d;
    };
    using Channel = Broadcast<Message, 64>;
    constexpr std::uint64_t kLast = 150'000;
    const auto channel = std::make_unique<Channel>();
    std::atomic<int> mistakes = 0, ready = 0;
    std::vector<Thread> readers;
    for (int r = 0; r < 3; ++r)
        readers.emplace_back([&, r] {
            Channel::Reader reader(*channel);
            ++ready;
            std::uint64_t last = 0, count = 0;
            Message m{};
            while (last < kLast) {
                if (!reader.read(m)) {
                    std::this_thread::yield();
                    continue;
                }
                ++count;
                if (m.a <= last || m.b != m.a || m.c != m.a || m.d != m.a) ++mistakes;
                last = m.a;
                if (count + reader.lost() != last) ++mistakes;
                if (r == 2 && count % 500 == 0) std::this_thread::sleep_for(std::chrono::microseconds(300));
            }
        });
    while (ready < 3) std::this_thread::yield();
    for (std::uint64_t i = 1; i <= kLast; ++i) {
        channel->publish({i, i, i, i});
        if (i % 512 == 0) std::this_thread::yield();
    }
    readers.clear();
    CHECK_EQ(mistakes.load(), 0);
}
