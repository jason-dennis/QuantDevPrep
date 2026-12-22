#include <cstdint>

#include "bench.h"
#include "small_vector.h"

BENCH("500,000 short lists: create, add 6 numbers, add them up, destroy") {
    bench.run(500'000, [&](std::size_t i) {
        SmallVector<std::uint64_t, 8> v;
        for (std::uint64_t k = 0; k < 6; ++k) v.push_back(i + k);
        std::uint64_t sum = 0;
        for (const std::uint64_t x : v) sum += x;
        qdp::keep(sum);
    });
}
