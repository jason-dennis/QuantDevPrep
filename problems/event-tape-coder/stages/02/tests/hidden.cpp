#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

TEST(LimitsOfTheInterval) {
    // Shares of 1/2 and 1/4 have no rounding errors.
    const EventCoder coder({{'N', 2}, {'C', 1}, {'T', 1}});
    const std::string message = "CNTNNCTN";
    const Interval i = coder.encode(message);
    CHECK_EQ(coder.decode(i.low, message.size()), message);
    CHECK_EQ(coder.decode(std::nextafter(i.high, 0.0), message.size()), message);
    CHECK(coder.decode(i.high, message.size()) != message);
}

TEST(EveryShortMessage) {
    const EventCoder coder({{'N', 7}, {'C', 4}, {'M', 1}, {'T', 1}});
    const std::string codes = "NCMT";
    for (int n = 0; n < 4 * 4 * 4 * 4 * 4 * 4; ++n) {
        std::string message;
        for (int k = 0, rest = n; k < 6; ++k, rest /= 4) message += codes[rest % 4];
        const Interval i = coder.encode(message);
        CHECK_EQ(coder.decode((i.low + i.high) / 2, 6), message);
    }
}

TEST(ValuesOutsideOfTheInterval) {
    const EventCoder coder({{'N', 1}, {'C', 1}});
    for (const double value : {-0.1, 1.0, 2.0, std::numeric_limits<double>::quiet_NaN()}) {
        bool thrown = false;
        try {
            coder.decode(value, 1);
        } catch (const std::invalid_argument&) {
            thrown = true;
        }
        CHECK(thrown);
    }
}

TEST(FirstAndLastNumber) {
    const EventCoder coder({{'N', 1}, {'C', 1}, {'T', 1}});
    CHECK_EQ(coder.decode(0.0, 5), std::string("NNNNN"));
    CHECK_EQ(coder.decode(std::nextafter(1.0, 0.0), 5), std::string("TTTTT"));
}
