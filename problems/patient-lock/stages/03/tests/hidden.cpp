#include <ctime>

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

#include "patient_lock.h"
#include "test.h"

using namespace std::chrono_literals;

namespace {
double thread_milliseconds() {
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1e3 + static_cast<double>(t.tv_nsec) / 1e6;
}
}  // namespace

TEST(NoTimeAtAll) {
    PatientLock lock;
    CHECK(lock.try_lock_for(0ns));
    CHECK(!lock.try_lock_for(0ns));
    CHECK(!lock.try_lock_for(-1h));
    lock.unlock();
    CHECK(lock.try_lock_for(-1h));
    lock.unlock();
}

TEST(WorksWithUniqueLock) {
    PatientLock lock;
    const std::unique_lock first(lock, 10ms);
    CHECK(first.owns_lock());
    const std::unique_lock second(lock, 10ms);
    CHECK(!second.owns_lock());
}

TEST(WaitingWithATimeoutNeedsLittleProcessorTime) {
    PatientLock lock;
    lock.lock();
    double used = 0;
    std::thread other([&] {
        const double before = thread_milliseconds();
        CHECK(!lock.try_lock_for(600ms));
        used = thread_milliseconds() - before;
    });
    other.join();
    lock.unlock();
    CHECK(used < 200);
}

TEST(GivingUpDoesNotDisturbTheSleepers) {
    PatientLock lock;
    int turns = 0;
    lock.lock();
    std::vector<std::thread> threads;
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&] {
            const std::lock_guard guard(lock);
            ++turns;
        });
    std::atomic<int> gave_up{0};
    std::vector<std::thread> impatient;
    for (int t = 0; t < 3; ++t)
        impatient.emplace_back([&, t] {
            if (!lock.try_lock_for(std::chrono::milliseconds(30 + 20 * t))) ++gave_up;
        });
    for (std::thread& t : impatient) t.join();
    CHECK_EQ(gave_up.load(), 3);
    CHECK(!lock.try_lock());
    lock.unlock();
    for (std::thread& t : threads) t.join();
    CHECK_EQ(turns, 3);
    CHECK(lock.try_lock());
    lock.unlock();
}

TEST(EverythingAtOnce) {
    PatientLock lock;
    long count = 0;
    std::atomic<long> successes{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 1'000; ++i) {
                if (t % 2 == 0) {
                    lock.lock();
                } else if (!lock.try_lock_for(std::chrono::microseconds(i % 100))) {
                    continue;
                }
                ++count;
                if (i % 64 == 0) std::this_thread::sleep_for(100us);
                lock.unlock();
                ++successes;
            }
        });
    for (std::thread& t : threads) t.join();
    CHECK_EQ(count, successes.load());
    CHECK(count >= 2'000);
}
