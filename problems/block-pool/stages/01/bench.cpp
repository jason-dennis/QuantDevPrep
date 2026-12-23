#include <vector>

#include "bench.h"
#include "block_pool.h"

BENCH("10,000,000 operations: return one block and take one") {
    BlockPool pool(64, 1'024);
    std::vector<void*> blocks(1'024);
    for (void*& b : blocks) b = pool.allocate();
    bench.run(10'000'000, 256, [&](std::size_t i) {
        void*& block = blocks[i * 7 % 1'024];
        pool.deallocate(block);
        block = pool.allocate();
        qdp::keep(block);
    });
}
