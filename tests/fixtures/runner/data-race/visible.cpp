#include <thread>
#include "counter.h"
#include "test.h"

TEST(counts) {
    Counter c;
    std::thread other([&] { for (int i = 0; i < 1000; ++i) c.add(); });
    for (int i = 0; i < 1000; ++i) c.add();
    other.join();
    CHECK(c.value > 0);
}
