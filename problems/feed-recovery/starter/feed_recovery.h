#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// All numbers from first to last, both included.
struct Range {
    std::uint64_t first;
    std::uint64_t last;

    bool operator==(const Range&) const = default;
};

class FeedRecovery {
public:
    using Handler = std::function<void(std::uint64_t number, const std::string& message)>;

    // on_message is called for every message, in the order of the numbers.
    explicit FeedRecovery(Handler on_message) { (void)on_message; }

    void receive(std::uint64_t number, std::string message) {
        (void)number;
        (void)message;
    }

    // The messages that are missing right now
    std::vector<Range> missing() const { return {}; }
};
