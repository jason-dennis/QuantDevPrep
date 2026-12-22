// Compiled into every test program by the runner.
//   tests --list <results>          lists the tests
//   tests --run <index> <results>   runs one test
#include <chrono>
#include <cstring>

#include "test.h"

int main(int argc, char** argv) {
    using namespace qdp::detail;
    using Clock = std::chrono::steady_clock;

    if (argc == 3 && std::strcmp(argv[1], "--list") == 0) {
        if (!open_results(argv[2])) return 2;
        for (const TestCase& test : tests())
            write_line("{\"type\":\"test\",\"name\":" + json(test.name) +
                       ",\"file\":" + json(test.file) +
                       ",\"line\":" + std::to_string(test.line) + "}");
        write_line("{\"type\":\"end\"}");
        return 0;
    }
    if (argc != 4 || std::strcmp(argv[1], "--run") != 0) return 2;

    const std::size_t index = std::strtoul(argv[2], nullptr, 10);
    if (index >= tests().size() || !open_results(argv[3])) return 2;
    prepare_process();
    test_thread() = std::this_thread::get_id();

    const auto start = Clock::now();
    try {
        tests()[index].body();
    } catch (const CheckFailed&) {
    } catch (const std::exception& e) {
        write_line("{\"type\":\"exception\",\"message\":" + json(e.what()) +
                   "}");
    } catch (...) {
        write_line("{\"type\":\"exception\",\"message\":\"unknown type\"}");
    }
    const std::chrono::duration<double, std::milli> time = Clock::now() - start;
    write_line("{\"type\":\"end\",\"ms\":" + std::to_string(time.count()) +
               "}");
    return 0;
}
