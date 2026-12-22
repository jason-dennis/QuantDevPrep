#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
bool close(double a, double b) { return std::abs(a - b) < 1e-12; }

bool refused(std::vector<EventWeight> table) {
    try {
        EventCoder coder(std::move(table));
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}
}  // namespace

TEST(BadTables) {
    CHECK(refused({}));
    CHECK(refused({{'N', 5}, {'C', 0}}));
    CHECK(refused({{'N', 5}, {'C', 1}, {'N', 2}}));
    CHECK(refused({{'N', 65'535}, {'C', 1}}));
    CHECK(refused({{'N', 4'294'967'295u}, {'C', 1}}));
    CHECK(!refused({{'N', 65'534}, {'C', 1}}));
}

TEST(UnknownEvent) {
    const EventCoder coder({{'N', 5}, {'C', 3}});
    bool thrown = false;
    try {
        coder.encode("NCX");
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(TheOrderOfTheTableCounts) {
    const Interval i = EventCoder({{'T', 2}, {'N', 5}, {'C', 3}}).encode("NT");
    CHECK(close(i.low, 0.2));
    CHECK(close(i.high, 0.3));
}

TEST(NegativeCharacters) {
    const EventCoder coder({{'\x80', 1}, {'\xff', 1}, {'\0', 2}});
    const Interval i = coder.encode(std::string("\xff\0", 2));
    CHECK(close(i.low, 0.375));
    CHECK(close(i.high, 0.5));
}

TEST(OnlyOneKindOfEvent) {
    const Interval i = EventCoder({{'N', 7}}).encode("NNNNNNNN");
    CHECK_EQ(i.low, 0.0);
    CHECK_EQ(i.high, 1.0);
}

TEST(WidthIsTheProductOfTheShares) {
    const EventCoder coder({{'N', 6}, {'C', 3}, {'M', 1}});
    const Interval i = coder.encode("NNCMNCNN");
    const double expected = std::pow(0.6, 5) * std::pow(0.3, 2) * 0.1;
    CHECK(close(i.high - i.low, expected));
}
