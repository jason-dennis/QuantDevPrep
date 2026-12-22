#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

using Strings = std::vector<std::string>;

TEST(ExampleInPieces) {
    Strings got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
    reader.feed(std::string_view("\0\2h", 3));
    CHECK(got.empty());
    reader.feed(std::string_view("i\0", 2));
    CHECK(got == (Strings{"hi"}));
    reader.feed(std::string_view("\3bye\0\1", 6));
    CHECK(got == (Strings{"hi", "bye"}));
    reader.feed("x");
    CHECK(got == (Strings{"hi", "bye", "x"}));
}

TEST(CompleteMessagesAreNotCopied) {
    const std::string bytes("i\0\3bye\0", 7);
    std::vector<const char*> where;
    FrameReader reader([&](std::string_view m) { where.push_back(m.data()); });
    reader.feed(std::string_view("\0\2h", 3));
    reader.feed(bytes);
    CHECK_EQ(where.size(), 2u);
    CHECK(where[1] == bytes.data() + 3);
}
