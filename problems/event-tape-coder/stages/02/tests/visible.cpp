#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
const std::vector<EventWeight> kTable{{'N', 5}, {'C', 3}, {'T', 2}};
}

TEST(DecodeTheExample) {
    const EventCoder coder(kTable);
    CHECK_EQ(coder.decode(0.38, 3), std::string("NCT"));
    CHECK_EQ(coder.decode(0.38, 1), std::string("N"));
    CHECK_EQ(coder.decode(0.38, 0), std::string());
}

TEST(ThereAndBack) {
    const EventCoder coder(kTable);
    for (const std::string message : {"T", "NN", "CTN", "TTTTT", "NCNCNNTNC"}) {
        const Interval i = coder.encode(message);
        CHECK_EQ(coder.decode((i.low + i.high) / 2, message.size()), message);
    }
}
