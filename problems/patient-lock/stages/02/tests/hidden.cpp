#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

#include "patient_lock.h"
#include "test.h"

// One forgotten thread is enough, and this test never ends.
TEST(NoWakeUpIsLost) {
    PatientLock lock;
    long count = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 3'000; ++i) {
                const std::lock_guard guard(lock);
                ++count;
                // Sometimes the owner loses the processor, and the others fall asleep.
                if ((i + t) % 8 == 0) std::this_thread::yield();
                if ((i + t) % 256 == 0) std::this_thread::sleep_for(std::chrono::microseconds(200));
            }
        });
    for (std::thread& t : threads) t.join();
    CHECK_EQ(count, 12'000);
}

TEST(TwoThreadsTakeTurns) {
    PatientLock lock;
    int count = 0;
    const auto work = [&] {
        for (int i = 0; i < 100; ++i) {
            lock.lock();
            ++count;
            std::this_thread::sleep_for(std::chrono::microseconds(300));
            lock.unlock();
        }
    };
    std::thread a(work);
    std::thread b(work);
    a.join();
    b.join();
    CHECK_EQ(count, 200);
}

TEST(TryLockBetweenSleepingThreads) {
    PatientLock lock;
    std::atomic<bool> stop{false};
    long count = 0;
    std::thread impatient([&] {
        while (!stop) {
            if (lock.try_lock()) {
                ++count;
                lock.unlock();
            }
            std::this_thread::yield();
        }
    });
    std::vector<std::thread> sleepers;
    for (int t = 0; t < 3; ++t)
        sleepers.emplace_back([&] {
            for (int i = 0; i < 60; ++i) {
                const std::lock_guard guard(lock);
                ++count;
                std::this_thread::sleep_for(std::chrono::microseconds(300));
            }
        });
    for (std::thread& t : sleepers) t.join();
    stop = true;
    impatient.join();
    CHECK(count >= 180);
}

TEST(TryLockStillDoesNotWait) {
    PatientLock lock;
    lock.lock();
    std::thread sleeper([&] {
        lock.lock();
        lock.unlock();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    CHECK(!lock.try_lock());
    lock.unlock();
    sleeper.join();
    CHECK(lock.try_lock());
    lock.unlock();
}
