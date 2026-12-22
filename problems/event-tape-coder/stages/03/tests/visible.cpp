#include <cmath>
#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
bool close(double a, double b, double by = 1e-9) { return std::abs(a - b) < by; }
}  // namespace

TEST(CostOfAMessage) {
    const EventCoder coder({{'N', 4}, {'C', 2}, {'M', 1}, {'T', 1}});
    CHECK(close(coder.bits("N"), 1.0));
    CHECK(close(coder.bits("NCMT"), 9.0));
    CHECK(close(coder.bits(""), 0.0));
}

TEST(CompareTables) {
    const std::vector<EventWeight> actual{{'N', 5}, {'C', 3}, {'T', 2}};
    CHECK(close(EventCoder(actual).average_bits(actual), 1.485, 0.001));
    CHECK(close(EventCoder({{'N', 1}, {'C', 1}, {'T', 1}}).average_bits(actual), 1.585, 0.001));
    CHECK(close(EventCoder({{'N', 1}, {'C', 1}, {'T', 8}}).average_bits(actual), 2.722, 0.001));
}

TEST(FittedTable) {
    const EventCoder coder = EventCoder::fitted("NNCNTNCN");
    CHECK(coder.table() == (std::vector<EventWeight>{{'C', 2}, {'N', 5}, {'T', 1}}));
}
