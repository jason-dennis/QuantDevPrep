#include <vector>

#include "bench.h"
#include "fill_planner.h"

BENCH("200 times 200 lots with 200 tries at 5 venues") {
    const std::vector<std::vector<double>> venues{
        {0.5, 0.5}, {0.2, 0.3, 0.5}, {0.6, 0.0, 0.0, 0.4}, {0.1, 0.1, 0.2, 0.2, 0.3, 0.1}, {0.3, 0.7}};
    bench.run(200, 1, [&](std::size_t) { qdp::keep(best_chance(200, 200, venues)); });
}
