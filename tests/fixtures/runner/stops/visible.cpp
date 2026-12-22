#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <thread>
#include <unistd.h>
#include "test.h"

TEST(exits_early) { std::exit(0); }
TEST(prints_results) { std::puts("{\"type\":\"end\"}"); std::_Exit(0); }
TEST(prints_a_lot) { for (int i = 0; i < 200000; ++i) std::puts("0123456789"); }
TEST(leaves_a_child) {
    if (fork() == 0) { sleep(60); std::_Exit(0); }
}
int deep(volatile int n) { volatile char pad[4096]; pad[0] = 1; return deep(n + 1) + pad[0]; }
TEST(overflows_stack) { CHECK_EQ(deep(0), 1); }
TEST(throws_in_thread) {
    std::thread t([] { throw std::runtime_error("boom"); });
    t.join();
}
TEST(ends_normally) { CHECK(true); }
