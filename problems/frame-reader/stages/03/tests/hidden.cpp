#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

using Strings = std::vector<std::string>;

TEST(WrongLengthInPieces) {
    Strings got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); }, 255);
    CHECK(reader.feed(std::string_view("\1", 1)));
    CHECK(!reader.feed(std::string_view("\0", 1)));
    CHECK(!reader.feed(""));
    reader.reset();
    CHECK(reader.feed(""));
    CHECK(reader.feed(std::string_view("\0\1a", 3)));
    CHECK(got == (Strings{"a"}));
}

TEST(WrongLengthAfterACompletedMessage) {
    Strings got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); }, 3);
    CHECK(reader.feed(std::string_view("\0\2a", 3)));
    CHECK(!reader.feed(std::string_view("b\0\1c\0\4\0\1d", 9)));
    CHECK(got == (Strings{"ab", "c"}));
    CHECK(!reader.feed(std::string_view("\0\1e", 3)));
    CHECK_EQ(got.size(), 2u);
}

TEST(HandlerResets) {
    for (const std::size_t cut : {0u, 1u, 3u, 6u}) {
        Strings got;
        FrameReader* self = nullptr;
        FrameReader reader([&](std::string_view m) {
            if (m == "stop!") self->reset();
            got.emplace_back(m);  // still valid
        });
        self = &reader;
        const std::string_view bytes("\0\5stop!\0\1a\0", 11);
        CHECK(reader.feed(bytes.substr(0, cut)));
        CHECK(reader.feed(bytes.substr(cut)));
        CHECK(got == (Strings{"stop!"}));
        CHECK(reader.feed(std::string_view("\0\1b", 3)));
        CHECK(got == (Strings{"stop!", "b"}));
    }
}

TEST(LongestAllowedMessage) {
    std::size_t length = 0;
    FrameReader reader([&](std::string_view m) { length = m.size(); });
    CHECK(reader.feed("\xff"));
    CHECK(reader.feed("\xff"));
    CHECK(reader.feed(std::string(65'534, 'x')));
    CHECK_EQ(length, 0u);
    CHECK(reader.feed("x"));
    CHECK_EQ(length, 65'535u);
}

TEST(OnlyEmptyMessagesAllowed) {
    int count = 0;
    FrameReader reader([&](std::string_view) { ++count; }, 0);
    CHECK(reader.feed(std::string_view("\0\0\0", 3)));
    CHECK(reader.feed(std::string_view("\0", 1)));
    CHECK_EQ(count, 2);
    CHECK(!reader.feed(std::string_view("\0\1", 2)));
}
