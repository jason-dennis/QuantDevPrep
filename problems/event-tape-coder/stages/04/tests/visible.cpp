#include <cstdint>
#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

TEST(PackAndUnpack) {
    const EventCoder coder({{'N', 5}, {'C', 3}, {'T', 2}});
    for (const std::string message : {"", "N", "T", "NCT", "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT"}) {
        const std::vector<std::uint8_t> bytes = coder.pack(message);
        CHECK_EQ(coder.unpack(bytes, message.size()), message);
    }
}

TEST(LongMessageIsSmall) {
    const EventCoder coder({{'N', 90}, {'C', 8}, {'T', 2}});
    std::string message;
    std::uint32_t random = 1;
    for (int i = 0; i < 100'000; ++i) {
        random = random * 1'664'525 + 1'013'904'223;
        const std::uint32_t r = (random >> 16) % 100;
        message += r < 90 ? 'N' : r < 98 ? 'C' : 'T';
    }
    const std::vector<std::uint8_t> bytes = coder.pack(message);
    CHECK(coder.unpack(bytes, message.size()) == message);
    CHECK(static_cast<double>(bytes.size()) <= coder.bits(message) / 8 * 1.01 + 16);
}

TEST(FittedToALongSample) {
    const std::string sample = std::string(300'000, 'N') + std::string(100'000, 'C') + "T";
    const std::vector<EventWeight> table = EventCoder::fitted(sample).table();
    CHECK_EQ(table.size(), 3u);
    CHECK(table[2].weight >= 1);
    CHECK(table[0].weight + table[1].weight + table[2].weight <= 65'535);
    const double ratio = static_cast<double>(table[1].weight) / table[0].weight;
    CHECK(ratio > 2.98 && ratio < 3.02);
}
