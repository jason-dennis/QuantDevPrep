#include <cstdint>
#include <cstdlib>
#include <deque>
#include <new>
#include <random>

#include "recent_events.h"
#include "test.h"

// Counts the memory that is in use right now.
namespace {
std::size_t in_use = 0;
constexpr std::size_t kExtra = 16;
}  // namespace

void* operator new(std::size_t size) {
    char* p = static_cast<char*>(std::malloc(size + kExtra));
    if (!p) throw std::bad_alloc();
    *reinterpret_cast<std::size_t*>(p) = size;
    in_use += size;
    return p + kExtra;
}
void operator delete(void* p) noexcept {
    if (!p) return;
    char* begin = static_cast<char*>(p) - kExtra;
    in_use -= *reinterpret_cast<std::size_t*>(begin);
    std::free(begin);
}
void operator delete(void* p, std::size_t) noexcept { operator delete(p); }

TEST(LongBreaks) {
    RecentEvents events;
    events.record(0);
    CHECK_EQ(events.count(299), 1u);
    CHECK_EQ(events.count(300), 0u);
    events.record(1'000'000'000'000);
    CHECK_EQ(events.count(1'000'000'000'000), 1u);
    events.record(1'000'000'000'300);
    CHECK_EQ(events.count(1'000'000'000'300), 1u);
}

TEST(CompareWithAllEvents) {
    std::mt19937 random(1);
    RecentEvents events;
    std::deque<Seconds> all;
    Seconds now = 0;
    for (int i = 0; i < 20'000; ++i) {
        now += static_cast<Seconds>(random() % 50 == 0 ? random() % 200 : random() % 2);
        if (random() % 4) {
            events.record(now);
            all.push_back(now);
        }
        while (!all.empty() && all.front() <= now - 300) all.pop_front();
        CHECK_EQ(events.count(now), all.size());
    }
}

TEST(MillionsOfEventsNeedLittleMemory) {
    const std::size_t before = in_use;
    RecentEvents events;
    for (int i = 0; i < 5'000'000; ++i) {
        events.record(i / 50'000);
        if (i % 1'000'000 == 0) CHECK(in_use - before < 100'000);
    }
    CHECK(in_use - before < 100'000);
    CHECK_EQ(events.count(99), 5'000'000u);
}
