#include <string>
#include <string_view>
#include <vector>

#include "frame_reader.h"
#include "test.h"

TEST(LongMessages) {
    for (const std::size_t length : {127u, 128u, 255u, 256u, 300u, 40'000u, 65'535u}) {
        std::vector<std::string> got;
        FrameReader reader([&](std::string_view m) { got.emplace_back(m); });
        std::string bytes;
        for (int i = 0; i < 2; ++i) {
            bytes += static_cast<char>(length >> 8);
            bytes += static_cast<char>(length & 255);
            bytes += std::string(length, static_cast<char>('a' + i));
        }
        reader.feed(bytes);
        CHECK_EQ(got.size(), 2u);
        CHECK(got[0] == std::string(length, 'a'));
        CHECK(got[1] == std::string(length, 'b'));
    }
}

TEST(ZerosInTheMessage) {
    std::string got;
    FrameReader reader([&](std::string_view m) { got = std::string(m); });
    reader.feed(std::string_view("\0\3\0x\0", 5));
    CHECK(got == std::string("\0x\0", 3));
}
