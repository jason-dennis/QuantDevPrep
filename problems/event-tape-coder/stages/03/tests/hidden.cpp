#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
bool close(double a, double b, double by = 1e-9) { return std::abs(a - b) < by; }

bool refused(const std::function<void()>& call) {
    try {
        call();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}
}  // namespace

TEST(BadInput) {
    const EventCoder coder({{'N', 1}, {'C', 1}});
    CHECK(refused([&] { coder.bits("NX"); }));
    CHECK(refused([&] { coder.average_bits({{'N', 1}, {'X', 1}}); }));
    CHECK(refused([&] { coder.average_bits({}); }));
    CHECK(refused([&] { coder.average_bits({{'N', 0}}); }));
    CHECK(refused([] { EventCoder::fitted(""); }));
}

TEST(LongMessage) {
    const EventCoder coder({{'N', 1}, {'C', 3}});
    CHECK(close(coder.bits(std::string(50'000, 'N')), 100'000.0, 1e-6));
}

TEST(WeightsOfTheActualTableAreOnlyShares) {
    const EventCoder coder({{'N', 3}, {'C', 1}});
    const double a = coder.average_bits({{'N', 1}, {'C', 1}});
    const double b = coder.average_bits({{'C', 4'000'000'000u}, {'N', 4'000'000'000u}});
    CHECK(close(a, b));
}

TEST(OneKindOfEventCostsNothing) {
    CHECK(close(EventCoder::fitted("NNNNNN").bits("NNNNNNNNNN"), 0.0));
}

TEST(NothingIsBetterThanTheFittedTable) {
    const std::string sample = "NNNNCNNTNCNNMNCNNN";
    const EventCoder best = EventCoder::fitted(sample);
    for (std::uint32_t n = 1; n < 9; ++n)
        for (std::uint32_t c = 1; c < 9; ++c)
            for (std::uint32_t t = 1; t < 9; ++t) {
                const EventCoder other({{'N', n}, {'C', c}, {'T', t}, {'M', 1}});
                CHECK(best.bits(sample) <= other.bits(sample) + 1e-9);
            }
}

TEST(FittedWithNegativeCharacters) {
    const EventCoder coder = EventCoder::fitted("b\xff" "ab");
    std::vector<EventWeight> expected{{'a', 1}, {'b', 2}};
    const EventWeight special{'\xff', 1};
    // The position depends on whether char has a sign on this machine.
    expected.insert(special.code < 'a' ? expected.begin() : expected.end(), special);
    CHECK(coder.table() == expected);
}
