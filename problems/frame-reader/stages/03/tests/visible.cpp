#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

using Strings = std::vector<std::string>;

TEST(TooLong) {
    Strings got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); }, 5);
    CHECK(reader.feed(std::string_view("\0\5hello", 7)));
    CHECK(!reader.feed(std::string_view("\0\1a\0\6", 5)));
    CHECK(got == (Strings{"hello", "a"}));
    CHECK(!reader.feed(std::string_view("\0\1b", 3)));
    CHECK_EQ(got.size(), 2u);
    reader.reset();
    CHECK(reader.feed(std::string_view("\0\1c", 3)));
    CHECK_EQ(got.back(), std::string("c"));
}

TEST(ResetInTheMiddle) {
    Strings got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
    CHECK(reader.feed(std::string_view("\0\5he", 4)));
    reader.reset();
    CHECK(reader.feed(std::string_view("\0\1a", 3)));
    CHECK(got == (Strings{"a"}));
}
