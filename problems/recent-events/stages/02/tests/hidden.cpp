#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <new>
#include <random>
#include <string>
#include <vector>

#include "recent_events.h"
#include "test.h"
#include "test_storage.h"

// Counts the memory that is in use right now. TestStorage does not count.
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

TEST(MessagesAreNotInMemory) {
    TestStorage storage;
    const std::size_t before = in_use;
    RecentEvents events(storage);
    const std::string message(2'000, 'm');
    for (int i = 0; i < 20'000; ++i) events.record(i / 100, message);
    CHECK(in_use - before < 200'000);
    CHECK_EQ(events.count(199), 20'000u);
    CHECK_EQ(events.messages(199, 150).size(), 100u);
}

TEST(AnyBytes) {
    TestStorage storage;
    RecentEvents events(storage);
    std::string all;
    for (int c = 0; c < 256; ++c) all += static_cast<char>(c);
    events.record(5, all);
    events.record(5, std::string(70'000, '\0'));
    events.record(5, "end");
    CHECK(events.messages(5, 5) == (std::vector<std::string>{all, std::string(70'000, '\0'), "end"}));
}

TEST(OnlyOneSmallRead) {
    TestStorage storage;
    RecentEvents events(storage);
    for (int now = 0; now < 200; ++now) events.record(now, std::to_string(now));
    storage.reads = 0;
    CHECK_EQ(events.messages(199, 77)[0], std::string("77"));
    CHECK(storage.reads <= 1);
    CHECK(events.messages(199, 500).empty());
    CHECK(storage.reads <= 1);
}

TEST(CompareWithAMap) {
    std::mt19937 random(4);
    TestStorage storage;
    RecentEvents events(storage);
    std::map<Seconds, std::vector<std::string>> all;
    Seconds now = 0;
    for (int i = 0; i < 20'000; ++i) {
        now += static_cast<Seconds>(random() % 200 == 0 ? random() % 700 : random() % 3 == 0);
        if (random() % 3) {
            const std::string message(random() % 20, static_cast<char>('a' + random() % 26));
            events.record(now, message);
            all[now].push_back(message);
        }
        while (!all.empty() && all.begin()->first <= now - 300) all.erase(all.begin());
        const Seconds time = std::max<Seconds>(0, now - static_cast<Seconds>(random() % 310));
        const auto expected = all.find(time);
        CHECK_EQ(events.messages(now, time), expected == all.end() ? std::vector<std::string>{} : expected->second);
        CHECK(storage.files() <= 20);
        std::size_t sum = 0;
        for (const auto& [t, m] : all) sum += m.size();
        CHECK_EQ(events.count(now), sum);
    }
}
