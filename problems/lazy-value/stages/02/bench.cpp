#include "bench.h"
#include "lazy_value.h"

BENCH("50,000,000 times get after the value was created") {
    auto create = [] { return 5L; };
    LazyValue<long, decltype(create)> value(create);
    value.get();
    bench.run(50'000'000, 4'096, [&](std::size_t) { qdp::keep(value.get()); });
}
