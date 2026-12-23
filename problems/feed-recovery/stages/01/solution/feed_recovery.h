#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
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
    explicit FeedRecovery(Handler on_message) : on_message_(std::move(on_message)) {}

    void receive(std::uint64_t number, std::string message) {
        if (number < next_) return;  // we had it before
        if (number > next_) {
            waiting_.emplace(number, std::move(message));
            return;
        }
        deliver(message);
        deliver_waiting();
    }

    // The messages that are missing right now
    std::vector<Range> missing() const {
        std::vector<Range> result;
        std::uint64_t expected = next_;
        for (const auto& [number, message] : waiting_) {
            if (number > expected) result.push_back({expected, number - 1});
            expected = number + 1;
        }
        return result;
    }

private:
    void deliver(const std::string& message) {
        const std::uint64_t number = next_++;
        on_message_(number, message);
    }

    void deliver_waiting() {
        while (!waiting_.empty() && waiting_.begin()->first == next_) {
            const std::string message = std::move(waiting_.begin()->second);
            waiting_.erase(waiting_.begin());
            deliver(message);
        }
    }

    Handler on_message_;
    std::uint64_t next_ = 1;
    std::map<std::uint64_t, std::string> waiting_;  // came too early
};
