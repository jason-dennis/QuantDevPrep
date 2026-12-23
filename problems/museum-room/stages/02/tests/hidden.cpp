#include <atomic>
#include <chrono>
#include <thread>
#include <utility>
#include <vector>

#include "museum_room.h"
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

TEST(ACleanerGetsInOnSunday) {
    MuseumRoom room;
    std::atomic<bool> closed = false;
    std::vector<Thread> visitors;
    // Without fairness, there is almost always somebody inside.
    for (int i = 0; i < 6; ++i)
        visitors.emplace_back([&] {
            while (!closed) {
                room.enter_visitor();
                std::this_thread::sleep_for(3ms);
                room.leave_visitor();
            }
        });
    std::this_thread::sleep_for(20ms);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 20; ++i) {
        room.enter_cleaner();
        room.leave_cleaner();
        std::this_thread::sleep_for(2ms);
    }
    const auto time = std::chrono::steady_clock::now() - start;
    closed = true;
    visitors.clear();
    CHECK(time < 3s);
}

TEST(AVisitorGetsInBetweenTheCleaners) {
    MuseumRoom room;
    std::atomic<bool> done = false;
    std::vector<Thread> cleaners;
    for (int i = 0; i < 4; ++i)
        cleaners.emplace_back([&] {
            while (!done) {
                room.enter_cleaner();
                std::this_thread::sleep_for(2ms);
                room.leave_cleaner();
            }
        });
    std::this_thread::sleep_for(20ms);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 20; ++i) {
        room.enter_visitor();
        room.leave_visitor();
    }
    const auto time = std::chrono::steady_clock::now() - start;
    done = true;
    cleaners.clear();
    CHECK(time < 3s);
}

TEST(TheWholeGroupEnters) {
    MuseumRoom room;
    std::atomic<int> inside = 0;
    room.enter_cleaner();
    std::vector<Thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([&] {
            room.enter_visitor();
            ++inside;
            while (inside < 4) std::this_thread::sleep_for(1ms);
            room.leave_visitor();
        });
    std::atomic<bool> second_cleaner = false;
    threads.emplace_back([&] {
        room.enter_cleaner();
        second_cleaner = inside == 4;
        room.leave_cleaner();
    });
    std::this_thread::sleep_for(60ms);
    room.leave_cleaner();
    threads.clear();
    CHECK(second_cleaner.load());
}

TEST(NeverTogetherWithACleaner) {
    MuseumRoom room;
    std::atomic<int> mistakes = 0;
    long data[2] = {0, 0};
    std::vector<Thread> threads;
    for (int t = 0; t < 3; ++t) {
        threads.emplace_back([&] {
            for (int i = 0; i < 1'500; ++i) {
                room.enter_cleaner();
                ++data[0];
                ++data[1];
                room.leave_cleaner();
            }
        });
        threads.emplace_back([&] {
            for (int i = 0; i < 1'500; ++i) {
                room.enter_visitor();
                if (data[0] != data[1]) ++mistakes;
                room.leave_visitor();
            }
        });
    }
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(data[0], 4'500);
}
