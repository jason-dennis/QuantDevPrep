#include "bench.h"
#include "small_task.h"

BENCH("20,000,000 times: create a task with 40 bytes, call it and destroy it") {
    long sum = 0;
    long a = 1, b = 2, c = 3, d = 4;
    bench.run(20'000'000, 1'024, [&](std::size_t i) {
        Task task([&sum, a, b, c, d] { sum += a + b + c + d; });
        a = static_cast<long>(i);
        task();
        qdp::keep(sum);
    });
}
