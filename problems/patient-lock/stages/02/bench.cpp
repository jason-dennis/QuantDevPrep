#include <cstdint>

#include "bench.h"
#include "patient_lock.h"

BENCH("5,000,000 times lock and unlock, nobody is asleep") {
    PatientLock lock;
    std::uint64_t count = 0;
    bench.run(5'000'000, [&](std::size_t) {
        lock.lock();
        ++count;
        qdp::keep(count);
        lock.unlock();
    });
}
