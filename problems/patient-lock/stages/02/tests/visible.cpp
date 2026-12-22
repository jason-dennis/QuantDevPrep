#include <ctime>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

#include "patient_lock.h"
#include "test.h"

namespace {
// Processor time that this thread has used so far
double thread_milliseconds() {
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
}
}  // namespace

TEST(StillSmall) { CHECK(sizeof(PatientLock) <= 4); }

TEST(WaitingNeedsNoProcessorTime) {
    PatientLock lock;
    double used = 0;
    lock.lock();
    std::thread other([&] {
        const double before = thread_milliseconds();
        lock.lock();
        used = thread_milliseconds() - before;
        lock.unlock();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    lock.unlock();
    other.join();
    CHECK(used < 100);
}

TEST(EverySleepingThreadGetsItsTurn) {
    PatientLock lock;
    int turns = 0;
    lock.lock();
    std::vector<std::thread> threads;
    for (int t = 0; t < 5; ++t)
        threads.emplace_back([&] {
            lock.lock();
            ++turns;
            lock.unlock();
        });
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    lock.unlock();
    for (std::thread& t : threads) t.join();
    CHECK_EQ(turns, 5);
}
