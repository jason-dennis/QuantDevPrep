#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "event_coder.h"
#include "test.h"

namespace {
std::string random_message(const std::vector<EventWeight>& table, std::size_t count,
                           std::uint32_t seed) {
    std::mt19937 random(seed);
    std::string all;
    for (const EventWeight& e : table) all.append(e.weight, e.code);
    std::string message(count, ' ');
    for (char& c : message) c = all[random() % all.size()];
    return message;
}

void check_round_trip(const EventCoder& coder, const std::string& message) {
    const std::vector<std::uint8_t> bytes = coder.pack(message);
    CHECK(coder.unpack(bytes, message.size()) == message);
    CHECK(static_cast<double>(bytes.size()) <= coder.bits(message) / 8 * 1.01 + 16);
}
}  // namespace

TEST(UnknownEventInPack) {
    const EventCoder coder({{'N', 1}, {'C', 1}});
    bool thrown = false;
    try {
        coder.pack("NNX");
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

TEST(ManyRandomTables) {
    std::mt19937 random(7);
    for (std::uint32_t round = 0; round < 300; ++round) {
        std::vector<EventWeight> table;
        const int size = 1 + static_cast<int>(random() % 12);
        for (int i = 0; i < size; ++i)
            table.push_back({static_cast<char>('a' + i), 1 + static_cast<std::uint32_t>(random() % 5'000)});
        check_round_trip(EventCoder(table), random_message(table, random() % 600, round));
    }
}

TEST(LargestTotalWeight) {
    const std::vector<EventWeight> table{{'a', 1}, {'b', 30'000}, {'c', 35'533}, {'d', 1}};
    const EventCoder coder(table);
    check_round_trip(coder, random_message(table, 100'000, 3));
    // Events that are extremely rare in the table, many times in a row
    check_round_trip(coder, std::string(5'000, 'a'));
    check_round_trip(coder, std::string(5'000, 'd'));
}

// The last part of the interval over and over brings the low end close to an
// overflow. One more event can then change many bytes that are already written.
TEST(OverflowMovesThroughManyBytes) {
    const EventCoder coder({{'a', 1}, {'b', 1}, {'c', 254}});
    std::mt19937 random(11);
    for (int round = 0; round < 2'000; ++round) {
        std::string message;
        while (message.size() < 300) {
            message += static_cast<char>('a' + random() % 2);
            message.append(random() % 60, 'c');
        }
        check_round_trip(coder, message);
    }
    const EventCoder thirds({{'a', 1}, {'b', 1}, {'c', 1}});
    for (std::size_t n = 0; n < 300; ++n) {
        check_round_trip(thirds, "a" + std::string(n, 'c') + "a");
        check_round_trip(thirds, std::string(n, 'b') + "cb");
    }
}

TEST(OneKindOfEventNeedsNoSpace) {
    const EventCoder coder({{'N', 3}});
    CHECK(coder.pack(std::string(1'000'000, 'N')).size() <= 16u);
    check_round_trip(coder, std::string(1'000, 'N'));
}

TEST(DamagedBytes) {
    std::mt19937 random(5);
    const std::vector<EventWeight> table{{'a', 9}, {'b', 40'000}, {'c', 3}, {'d', 777}};
    const EventCoder coder(table);
    CHECK_EQ(coder.unpack({}, 1'000).size(), 1'000u);
    CHECK_EQ(coder.unpack(std::vector<std::uint8_t>(50, 255), 1'000).size(), 1'000u);
    std::vector<std::uint8_t> bytes = coder.pack(random_message(table, 2'000, 1));
    bytes.resize(bytes.size() / 2);
    CHECK_EQ(coder.unpack(bytes, 2'000).size(), 2'000u);
    for (int round = 0; round < 200; ++round) {
        std::vector<std::uint8_t> noise(random() % 100);
        for (std::uint8_t& b : noise) b = static_cast<std::uint8_t>(random());
        const std::string events = coder.unpack(noise, 500);
        CHECK_EQ(events.size(), 500u);
        CHECK(events.find_first_not_of("abcd") == std::string::npos);
    }
}

TEST(FittedKeepsRareEvents) {
    // 255 codes appear once, and one of them very often.
    std::string sample(2'000'000, 'N');
    for (int c = 0; c < 256; ++c) sample += static_cast<char>(c);
    const EventCoder coder = EventCoder::fitted(sample);
    CHECK_EQ(coder.table().size(), 256u);
    std::uint64_t total = 0;
    for (const EventWeight& e : coder.table()) {
        CHECK(e.weight >= 1);
        total += e.weight;
    }
    CHECK(total <= 65'535);
    check_round_trip(coder, sample.substr(1'990'000));
}

TEST(FittedIsExactForSmallSamples) {
    const std::string sample = std::string(65'000, 'a') + std::string(535, 'b');
    CHECK(EventCoder::fitted(sample).table() ==
          (std::vector<EventWeight>{{'a', 65'000}, {'b', 535}}));
}
