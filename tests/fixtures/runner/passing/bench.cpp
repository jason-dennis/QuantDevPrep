#include "add.h"
#include "bench.h"

BENCH("1,000,000 additions") {
    bench.run(1'000'000, [&](std::size_t i) { qdp::keep(add(static_cast<int>(i), 1)); });
}
