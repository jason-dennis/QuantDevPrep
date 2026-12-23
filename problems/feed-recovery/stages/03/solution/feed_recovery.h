#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// All numbers from first to last, both included.
struct Range {
    std::uint64_t first;
    std::uint64_t last;

    bool operator==(const Range&) const = default;
};

using Nanos = std::int64_t;

class FeedRecovery {
public:
    using Handler = std::function<void(std::uint64_t number, const std::string& message)>;

    // on_message is called for every message, in the order of the numbers.
    FeedRecovery(Handler on_message, Nanos wait, Nanos retry,
                 std::size_t max_waiting = std::numeric_limits<std::size_t>::max(), Handler on_snapshot = {})
        : on_message_(std::move(on_message)), on_snapshot_(std::move(on_snapshot)),
          wait_(wait), retry_(retry), max_waiting_(max_waiting) {}

    void receive(Nanos now, std::uint64_t number, std::string message) {
        if (number < next_) return;  // we had it before
        if (lost_) return;
        if (number > highest_) {
            // Everything between the highest number so far and this one is a new gap.
            const std::uint64_t first = std::max(next_, highest_ + 1);
            if (first < number) gaps_.emplace(first, Gap{number - 1, now + wait_});
            highest_ = number;
        } else if (!close_gap(number)) {
            return;  // it is waiting already
        }
        if (number > next_) {
            waiting_.emplace(number, std::move(message));
            if (waiting_.size() > max_waiting_) {
                lost_ = true;
                waiting_.clear();
                gaps_.clear();
            }
            return;
        }
        deliver(message);
        deliver_waiting();
    }

    // The messages that are missing right now
    std::vector<Range> missing() const {
        std::vector<Range> result;
        for (const auto& [first, gap] : gaps_) result.push_back({first, gap.last});
        return result;
    }

    // The messages that we should ask for now
    std::vector<Range> requests(Nanos now) {
        std::vector<Range> result;
        for (auto& [first, gap] : gaps_) {
            if (gap.next_request > now) continue;
            result.push_back({first, gap.last});
            gap.next_request = now + retry_;
        }
        return result;
    }

    bool needs_snapshot() const { return lost_; }

    // The state of the exchange after message number `last`
    bool snapshot(std::uint64_t last, const std::string& state) {
        if (last < next_) return false;
        next_ = last + 1;
        // After giving up, we know nothing about later messages.
        highest_ = lost_ ? last : std::max(highest_, last);
        lost_ = false;
        waiting_.erase(waiting_.begin(), waiting_.upper_bound(last));
        while (!gaps_.empty() && gaps_.begin()->first <= last) {
            const Gap gap = gaps_.begin()->second;
            gaps_.erase(gaps_.begin());
            if (gap.last > last) gaps_.emplace(last + 1, gap);
        }
        if (on_snapshot_) on_snapshot_(last, state);
        deliver_waiting();
        return true;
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

    struct Gap {
        std::uint64_t last;
        Nanos next_request;
    };

    // Takes this number out of its gap. The rest keeps its time.
    bool close_gap(std::uint64_t number) {
        auto it = gaps_.upper_bound(number);
        if (it == gaps_.begin()) return false;
        --it;
        const std::uint64_t first = it->first;
        const Gap gap = it->second;
        if (number > gap.last) return false;
        gaps_.erase(it);
        if (first < number) gaps_.emplace(first, Gap{number - 1, gap.next_request});
        if (number < gap.last) gaps_.emplace(number + 1, gap);
        return true;
    }

    Handler on_message_;
    Handler on_snapshot_;
    std::uint64_t next_ = 1;
    std::map<std::uint64_t, std::string> waiting_;  // came too early
    Nanos wait_;
    Nanos retry_;
    std::uint64_t highest_ = 0;
    std::map<std::uint64_t, Gap> gaps_;  // by their first number
    std::size_t max_waiting_;
    bool lost_ = false;
};
