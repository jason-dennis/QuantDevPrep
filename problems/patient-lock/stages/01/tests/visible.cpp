#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

#include "patient_lock.h"
#include "test.h"

TEST(Size) { CHECK(sizeof(PatientLock) <= 4); }

TEST(OneThread) {
    PatientLock lock;
    lock.lock();
    CHECK(!lock.try_lock());
    lock.unlock();
    CHECK(lock.try_lock());
    CHECK(!lock.try_lock());
    lock.unlock();
}

TEST(CountTogether) {
    PatientLock lock;
    long count = 0;  // not atomic, only the lock protects it
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int i = 0; i < 20'000; ++i) {
                const std::lock_guard guard(lock);
                ++count;
            }
        });
    for (std::thread& t : threads) t.join();
    CHECK_EQ(count, 80'000);
}
