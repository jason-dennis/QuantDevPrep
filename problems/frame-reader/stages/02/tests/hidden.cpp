#include <algorithm>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

namespace {
std::string framed(const std::vector<std::string>& messages) {
    std::string bytes;
    for (const std::string& m : messages) {
        bytes += static_cast<char>(m.size() >> 8);
        bytes += static_cast<char>(m.size() & 255);
        bytes += m;
    }
    return bytes;
}

// Every piece has its own memory, which is gone right after the call.
void feed_copy(FrameReader& reader, std::string_view piece) {
    const auto memory = std::make_unique<char[]>(piece.size() + 1);
    std::copy(piece.begin(), piece.end(), memory.get());
    reader.feed(std::string_view(memory.get(), piece.size()));
}
}  // namespace

TEST(OneByteAtATime) {
    const std::vector<std::string> messages{"", "a", "", "", "hello", std::string(700, 'z'), ""};
    std::vector<std::string> got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
    for (const char c : framed(messages)) feed_copy(reader, std::string_view(&c, 1));
    CHECK(got == messages);
}

TEST(EveryPossibleTwoCuts) {
    const std::vector<std::string> messages{"ab", "", "cde", "f"};
    const std::string bytes = framed(messages);
    for (std::size_t a = 0; a <= bytes.size(); ++a)
        for (std::size_t b = a; b <= bytes.size(); ++b) {
            std::vector<std::string> got;
            FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
            feed_copy(reader, std::string_view(bytes).substr(0, a));
            feed_copy(reader, std::string_view(bytes).substr(a, b - a));
            feed_copy(reader, std::string_view(bytes).substr(b));
            CHECK(got == messages);
        }
}

TEST(RandomPieces) {
    std::mt19937 random(3);
    std::vector<std::string> messages;
    for (int i = 0; i < 2'000; ++i)
        messages.emplace_back(random() % 400, static_cast<char>(random() % 256));
    const std::string bytes = framed(messages);
    std::vector<std::string> got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
    for (std::size_t at = 0; at < bytes.size();) {
        const std::size_t size = random() % 900;
        feed_copy(reader, std::string_view(bytes).substr(at, size));
        at += size;
    }
    CHECK(got == messages);
}
