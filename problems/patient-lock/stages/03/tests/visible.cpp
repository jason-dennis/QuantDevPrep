#include <chrono>
#include <thread>

#include "patient_lock.h"
#include "test.h"

using namespace std::chrono_literals;

TEST(GiveUpAfterTheTimeout) {
    PatientLock lock;
    lock.lock();
    std::thread other([&] {
        const auto start = std::chrono::steady_clock::now();
        CHECK(!lock.try_lock_for(50ms));
        CHECK(std::chrono::steady_clock::now() - start >= 50ms);
    });
    other.join();
    lock.unlock();
    CHECK(lock.try_lock_for(50ms));
    lock.unlock();
}

TEST(GetTheLockInTime) {
    PatientLock lock;
    lock.lock();
    bool success = false;
    std::thread other([&] {
        success = lock.try_lock_for(5s);
        if (success) lock.unlock();
    });
    std::this_thread::sleep_for(100ms);
    lock.unlock();
    other.join();
    CHECK(success);
}
