// Compiled into every benchmark program by the runner: bench <results>
#include "bench.h"

int main(int argc, char** argv) {
    if (argc != 2 || !qdp::detail::open_results(argv[1])) return 2;
    qdp::detail::prepare_process();
    qdp::Bench bench;
    qdp_bench_body(bench);
    if (!bench.has_result()) {
        std::fputs("BENCH did not call bench.run().\n", stderr);
        return 3;
    }
    qdp::detail::write_line(bench.to_json(qdp_bench_description));
    return 0;
}
