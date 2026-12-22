#include <algorithm>
#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "recent_events.h"
#include "test.h"
#include "test_storage.h"

TEST(HalfOnTheDisk) {
    TestStorage storage;
    RecentEvents events(storage);
    std::vector<std::string> expected;
    for (int i = 0; i < 1'000; ++i) {
        expected.push_back(std::to_string(i) + std::string(150, 'x'));
        events.record(7, expected.back());
        if (i % 50 == 0) CHECK(events.messages(7, 7) == expected);
    }
    storage.reads = 0;
    CHECK(events.messages(7, 7) == expected);
    CHECK_EQ(storage.reads, 1);
    CHECK(storage.appends >= 1);
}

TEST(VeryLargeMessage) {
    TestStorage storage;
    RecentEvents events(storage);
    const std::string large(500'000, 'L');
    events.record(1, "a");
    events.record(1, large);
    events.record(1, "b");
    CHECK(events.messages(1, 1) == (std::vector<std::string>{"a", large, "b"}));
}

TEST(FilesThatWereNeverWritten) {
    TestStorage storage;
    RecentEvents events(storage);
    for (int now = 0; now < 100'000; now += 97) {
        events.record(now, "small");
        CHECK_EQ(events.messages(now, now).size(), 1u);
        CHECK(storage.files() <= 20);
    }
    events.count(200'000);
    CHECK_EQ(storage.files(), 0u);
    events.record(200'000, "again");
    CHECK_EQ(events.messages(200'000, 200'000)[0], std::string("again"));
}

TEST(CompareAgainWithAMap) {
    std::mt19937 random(8);
    TestStorage storage;
    RecentEvents events(storage);
    std::map<Seconds, std::vector<std::string>> all;
    Seconds now = 0;
    for (int i = 0; i < 10'000; ++i) {
        now += static_cast<Seconds>(random() % 300 == 0 ? random() % 700 : random() % 5 == 0);
        if (random() % 4) {
            const std::string message(random() % 9'000, static_cast<char>('a' + random() % 26));
            events.record(now, message);
            all[now].push_back(message);
        }
        while (!all.empty() && all.begin()->first <= now - 300) all.erase(all.begin());
        const Seconds time = std::max<Seconds>(0, now - static_cast<Seconds>(random() % (i % 2 ? 310 : 4)));
        const auto expected = all.find(time);
        storage.reads = 0;
        CHECK(events.messages(now, time) == (expected == all.end() ? std::vector<std::string>{} : expected->second));
        CHECK(storage.reads <= 1);
        CHECK(storage.files() <= 20);
    }
}
