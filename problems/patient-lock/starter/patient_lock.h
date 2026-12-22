#pragma once
#include <atomic>

#include "cpu_relax.h"

class PatientLock {
public:
    PatientLock() = default;
    PatientLock(const PatientLock&) = delete;
    PatientLock& operator=(const PatientLock&) = delete;

    // Waits until this thread has the lock.
    void lock() {}

    // Takes the lock only if it is free right now.
    bool try_lock() { return false; }

    // Gives the lock back. Only its owner calls this.
    void unlock() {}
};
