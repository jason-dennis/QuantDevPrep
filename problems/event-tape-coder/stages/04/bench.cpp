#include <cstdint>
#include <string>
#include <vector>

#include "bench.h"
#include "event_coder.h"

namespace {
std::string day() {
    std::string message;
    std::uint32_t random = 1;
    for (int i = 0; i < 1'000; ++i) {
        random = random * 1'664'525 + 1'013'904'223;
        const std::uint32_t r = (random >> 16) % 100;
        message += r < 60 ? 'N' : r < 90 ? 'C' : r < 97 ? 'M' : 'T';
    }
    return message;
}
}  // namespace

BENCH("5,000 times pack and unpack 1,000 events") {
    const std::string message = day();
    const EventCoder coder = EventCoder::fitted(message);
    bench.run(5'000, [&](std::size_t) {
        const std::vector<std::uint8_t> bytes = coder.pack(message);
        qdp::keep(coder.unpack(bytes, message.size()));
    });
}
