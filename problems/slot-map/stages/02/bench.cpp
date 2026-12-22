#include <cstdint>
#include <random>
#include <vector>

#include "bench.h"
#include "slot_map.h"

BENCH("1,000,000 operations on 10,000 objects: 80% get, 20% erase and insert") {
    SlotMap<std::uint64_t> m;
    m.reserve(10'001);
    std::vector<Handle> handles;
    for (std::uint64_t i = 0; i < 10'000; ++i) handles.push_back(m.insert(i));
    std::mt19937 rng(3);
    std::vector<std::uint32_t> random(1'000'000);
    for (auto& r : random) r = rng();
    bench.run(random.size(), [&](std::size_t i) {
        Handle& h = handles[random[i] % handles.size()];
        if (random[i] / 16384 % 5 == 0) {
            m.erase(h);
            h = m.insert(i);
        } else {
            qdp::keep(*m.get(h));
        }
    });
}
