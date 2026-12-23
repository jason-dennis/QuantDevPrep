#include "bench.h"
#include "flat_map.h"

BENCH("5,000,000 searches in 1,000,000 entries, half of them without success") {
    FlatMap<> map(1'000'000);
    for (std::uint64_t i = 0; i < 1'000'000; ++i) map.insert(i * 2, static_cast<std::uint32_t>(i));
    bench.run(5'000'000, 256, [&](std::size_t i) { qdp::keep(map.find(i * 2'654'435'761ULL % 2'000'000)); });
}
