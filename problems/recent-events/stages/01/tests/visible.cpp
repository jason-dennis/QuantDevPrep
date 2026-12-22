#include "recent_events.h"
#include "test.h"

TEST(ExampleFromTheDescription) {
    RecentEvents events;
    CHECK_EQ(events.count(0), 0u);
    events.record(10);
    events.record(10);
    events.record(300);
    CHECK_EQ(events.count(300), 3u);
    CHECK_EQ(events.count(309), 3u);
    CHECK_EQ(events.count(310), 1u);
    CHECK_EQ(events.count(599), 1u);
    CHECK_EQ(events.count(600), 0u);
}
