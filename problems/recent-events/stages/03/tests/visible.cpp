#include <string>
#include <vector>

#include "recent_events.h"
#include "test.h"
#include "test_storage.h"

using Messages = std::vector<std::string>;

TEST(FewCalls) {
    TestStorage storage;
    RecentEvents events(storage);
    for (int i = 0; i < 100'000; ++i) events.record(i / 1'000, std::string(100, 'x'));
    // 10 MB in pieces of 64 KB, and a few more at the end of the files
    CHECK(storage.appends <= 180);
    CHECK_EQ(events.count(99), 100'000u);
    CHECK_EQ(events.messages(99, 42).size(), 1'000u);
    CHECK_EQ(events.messages(99, 99).size(), 1'000u);
}

TEST(NotOnTheDiskYet) {
    TestStorage storage;
    RecentEvents events(storage);
    events.record(10, "a");
    events.record(10, "b");
    CHECK_EQ(events.messages(10, 10), (Messages{"a", "b"}));
    CHECK_EQ(storage.appends, 0);
    CHECK_EQ(storage.reads, 0);
    CHECK_EQ(events.count(1'000), 0u);
}
