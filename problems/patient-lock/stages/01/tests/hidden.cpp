#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "patient_lock.h"
#include "test.h"

TEST(TheOtherThreadHasToWait) {
    PatientLock lock;
    std::atomic<bool> inside{false};
    lock.lock();
    std::thread other([&] {
        lock.lock();
        inside = true;
        lock.unlock();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    CHECK(!inside);
    lock.unlock();
    other.join();
    CHECK(inside);
}

TEST(TryLockOfAFreeLockNeverFails) {
    PatientLock lock;
    int failed = 0;
    for (int i = 0; i < 100'000; ++i) {
        if (!lock.try_lock()) {
            ++failed;
            continue;
        }
        lock.unlock();
    }
    CHECK_EQ(failed, 0);
}

TEST(TryLockWithSeveralThreads) {
    PatientLock lock;
    long count = 0;
    std::atomic<long> successes{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            long mine = 0;
            for (int i = 0; i < 20'000; ++i) {
                const std::unique_lock guard(lock, std::try_to_lock);
                if (!guard) continue;
                ++count;
                ++mine;
            }
            successes += mine;
        });
    for (std::thread& t : threads) t.join();
    CHECK_EQ(count, successes.load());
    CHECK(count > 0);
}

// If acquire or release is missing, TSan reports the access to the string.
TEST(EverythingBeforeUnlockIsVisible) {
    PatientLock lock;
    std::string text;
    std::vector<std::thread> threads;
    for (int t = 0; t < 3; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 3'000; ++i) {
                const std::lock_guard guard(lock);
                text += static_cast<char>('a' + t);
                if (text.size() > 100) text.clear();
            }
        });
    for (std::thread& t : threads) t.join();
    CHECK(text.size() <= 100);
}

TEST(ManyLocksAreIndependent) {
    std::vector<PatientLock> locks(1'000);
    for (PatientLock& l : locks) l.lock();
    locks[500].unlock();
    CHECK(locks[500].try_lock());
    CHECK(!locks[499].try_lock());
    CHECK(!locks[501].try_lock());
    for (PatientLock& l : locks) l.unlock();
}
