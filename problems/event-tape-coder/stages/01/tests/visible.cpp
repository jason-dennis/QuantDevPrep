#include <cmath>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-12; }
const std::vector<EventWeight> kTable{{'N', 5}, {'C', 3}, {'T', 2}};
}  // namespace

TEST(SingleEvents) {
    const EventCoder coder(kTable);
    CHECK(close(coder.encode("N").low, 0.0));
    CHECK(close(coder.encode("N").high, 0.5));
    CHECK(close(coder.encode("C").low, 0.5));
    CHECK(close(coder.encode("C").high, 0.8));
    CHECK(close(coder.encode("T").low, 0.8));
    CHECK(close(coder.encode("T").high, 1.0));
}

TEST(ExampleFromTheDescription) {
    const Interval i = EventCoder(kTable).encode("NCT");
    CHECK(close(i.low, 0.37));
    CHECK(close(i.high, 0.4));
}

TEST(EmptyMessage) {
    const Interval i = EventCoder(kTable).encode("");
    CHECK_EQ(i.low, 0.0);
    CHECK_EQ(i.high, 1.0);
}
