#include <cstdint>
#include <string>
#include <string_view>

#include "bench.h"
#include "frame_reader.h"

BENCH("200,000 pieces of 1,400 bytes with messages of 38 bytes") {
    std::string bytes;
    for (int i = 0; i < 1'400; ++i) {
        bytes += std::string_view("\0\46", 2);
        bytes.append(38, 'x');
    }
    std::uint64_t total = 0;
    FrameReader reader([&](std::string_view m) { total += m.size(); });
    bench.run(200'000, [&](std::size_t i) {
        reader.feed(std::string_view(bytes).substr(i % 40 * 1'400, 1'400));
    });
    qdp::keep(total);
}
