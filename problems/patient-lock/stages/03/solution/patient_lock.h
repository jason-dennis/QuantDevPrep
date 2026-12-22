#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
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
        // From now on, whoever unlocks has to wake somebody up. We do not know
        // if other threads are asleep too, so we also take the lock in this state.
        while (state_.exchange(kLockedWithSleepers, std::memory_order_acquire) != kFree)
            state_.wait(kLockedWithSleepers, std::memory_order_relaxed);
    }

    bool try_lock() {
        // Reading is cheap. Writing takes the cache line away from the owner.
        std::uint32_t expected = kFree;
        return state_.load(std::memory_order_relaxed) == kFree &&
               state_.compare_exchange_strong(expected, kLocked, std::memory_order_acquire,
                                              std::memory_order_relaxed);
    }

    bool try_lock_for(std::chrono::nanoseconds timeout) {
        const auto start = std::chrono::steady_clock::now();
        if (spin()) return true;
        // An atomic cannot wait with a time limit. We look again and again, with
        // longer and longer pauses. Nobody has to wake us up, so there is nothing
        // to clean up if we give up.
        std::chrono::nanoseconds pause = std::chrono::microseconds(20);
        while (!try_lock()) {
            const auto left = timeout - (std::chrono::steady_clock::now() - start);
            if (left <= left.zero()) return false;
            std::this_thread::sleep_for(std::min<std::chrono::nanoseconds>(pause, left));
            pause = std::min<std::chrono::nanoseconds>(pause * 2, std::chrono::milliseconds(1));
        }
        return true;
    }

    void unlock() {
        if (state_.exchange(kFree, std::memory_order_release) == kLockedWithSleepers)
            state_.notify_one();
    }

private:
    static constexpr std::uint32_t kFree = 0;
    static constexpr std::uint32_t kLocked = 1;
    static constexpr std::uint32_t kLockedWithSleepers = 2;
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
