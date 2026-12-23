#include <atomic>
#include <chrono>
#include <ctime>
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

TEST(NeverTogetherWithACleaner) {
    MuseumRoom room;
    std::atomic<int> visitors = 0, cleaners = 0, mistakes = 0;
    long data[2] = {0, 0};  // not atomic, so the lock has to protect it
    std::vector<Thread> threads;
    for (int t = 0; t < 3; ++t) {
        threads.emplace_back([&] {
            for (int i = 0; i < 1'500; ++i) {
                room.enter_cleaner();
                if (++cleaners != 1 || visitors != 0) ++mistakes;
                ++data[0];
                ++data[1];
                --cleaners;
                room.leave_cleaner();
            }
        });
        threads.emplace_back([&] {
            for (int i = 0; i < 1'500; ++i) {
                room.enter_visitor();
                ++visitors;
                if (cleaners != 0 || data[0] != data[1]) ++mistakes;
                --visitors;
                room.leave_visitor();
            }
        });
    }
    threads.clear();
    CHECK_EQ(mistakes.load(), 0);
    CHECK_EQ(data[0], 4'500);
}

TEST(WaitingThreadsSleep) {
    MuseumRoom room;
    room.enter_cleaner();
    std::vector<Thread> threads;
    for (int i = 0; i < 2; ++i) {
        threads.emplace_back([&] {
            room.enter_visitor();
            room.leave_visitor();
        });
        threads.emplace_back([&] {
            room.enter_cleaner();
            room.leave_cleaner();
        });
    }
    std::this_thread::sleep_for(20ms);
    const std::clock_t before = std::clock();  // the time that all threads have worked
    std::this_thread::sleep_for(300ms);
    const double worked = static_cast<double>(std::clock() - before) / CLOCKS_PER_SEC;
    room.leave_cleaner();
    threads.clear();
    CHECK(worked < 0.15);
}
