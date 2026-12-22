#include <string>
#include <vector>

#include "recent_events.h"
#include "test.h"
#include "test_storage.h"

using Messages = std::vector<std::string>;

TEST(MessagesOfOneSecond) {
    TestStorage storage;
    RecentEvents events(storage);
    events.record(10, "a");
    events.record(10, "");
    events.record(11, "b");
    CHECK_EQ(events.messages(11, 10), (Messages{"a", ""}));
    CHECK_EQ(events.messages(11, 11), (Messages{"b"}));
    CHECK_EQ(events.messages(11, 12), (Messages{}));
    CHECK_EQ(events.messages(309, 10), (Messages{"a", ""}));
    CHECK_EQ(events.messages(310, 10), (Messages{}));
    CHECK_EQ(events.count(310), 1u);
}

TEST(OldFilesAreRemoved) {
    TestStorage storage;
    RecentEvents events(storage);
    for (int now = 0; now < 3'000; ++now) {
        events.record(now, std::string(1'000, 'x'));
        CHECK(storage.files() <= 20);
        CHECK(storage.bytes() < 700'000);
    }
    events.count(4'000);
    CHECK_EQ(storage.bytes(), 0u);
}
