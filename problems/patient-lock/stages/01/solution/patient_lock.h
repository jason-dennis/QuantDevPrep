#pragma once
#include <atomic>
#include <cstdint>
#include <thread>

#include "cpu_relax.h"

class PatientLock {
public:
    PatientLock() = default;
    PatientLock(const PatientLock&) = delete;
    PatientLock& operator=(const PatientLock&) = delete;

    void lock() {
        if (spin()) return;
        while (!try_lock()) std::this_thread::yield();
    }

    bool try_lock() {
        // Reading is cheap. Writing takes the cache line away from the owner.
        std::uint32_t expected = kFree;
        return state_.load(std::memory_order_relaxed) == kFree &&
               state_.compare_exchange_strong(expected, kLocked, std::memory_order_acquire,
                                              std::memory_order_relaxed);
    }

    void unlock() {
        state_.store(kFree, std::memory_order_release);
    }

private:
    static constexpr std::uint32_t kFree = 0;
    static constexpr std::uint32_t kLocked = 1;
    static constexpr int kSpins = 100;

    // The usual case: the owner is done very soon.
    bool spin() {
        for (int i = 0; i < kSpins; ++i) {
            if (try_lock()) return true;
            cpu_relax();
        }
        return false;
    }

    std::atomic<std::uint32_t> state_{kFree};
};
