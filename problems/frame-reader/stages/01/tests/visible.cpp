#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

TEST(ThreeMessages) {
    std::vector<std::string> got;
    FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
    reader.feed(std::string_view("\0\2hi\0\0\0\3bye", 11));
    CHECK(got == (std::vector<std::string>{"hi", "", "bye"}));
    reader.feed("");
    CHECK_EQ(got.size(), 3u);
}
