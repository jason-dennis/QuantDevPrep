#include <cstdint>

#include "bench.h"
#include "spsc_queue.h"

BENCH("2,000,000 times push and pop on one thread, capacity 1024") {
    SpscQueue<std::uint64_t> q(1024);
    for (std::uint64_t i = 0; i < 500; ++i) q.try_push(std::uint64_t{i});
    bench.run(2'000'000, [&](std::size_t i) {
        q.try_push(std::uint64_t{i});
        qdp::keep(q.try_pop());
    });
}
