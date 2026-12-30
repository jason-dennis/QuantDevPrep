#include <atomic>
#include <cstdlib>
#include <new>
#include <vector>

#include "monitor.h"
#include "test.h"

namespace {
std::atomic<long> allocations{0};
}  // namespace

[[gnu::noinline]] void* operator new(std::size_t size) {
    ++allocations;
    if (void* memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc();
}
[[gnu::noinline]] void operator delete(void* memory) noexcept { std::free(memory); }
[[gnu::noinline]] void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

TEST(NoMemoryForKnownClients) {
    Monitor m(1'000);
    for (int c = 0; c < 1'000; ++c) m.heard(c, 0);
    const long before = allocations;
    for (int round = 1; round <= 50; ++round)
        for (int c = 0; c < 1'000; ++c) m.heard((c * 7) % 1'000, round);
    for (int c = 0; c < 1'000; ++c) m.set_timeout(c, 500 + c);
    CHECK_EQ(allocations - before, 0);
    CHECK_EQ(m.next_deadline().value(), 550);
}

TEST(AMillionHeartbeats) {
    Monitor m(10'000);
    for (int c = 0; c < 100'000; ++c) m.heard(c, 0);
    for (int i = 1; i <= 1'000'000; ++i) m.heard(static_cast<int>(i * 7'919LL % 100'000), i / 100);
    CHECK_EQ(m.expired(30'000).size(), 100'000u);
    CHECK(!m.next_deadline().has_value());
}
