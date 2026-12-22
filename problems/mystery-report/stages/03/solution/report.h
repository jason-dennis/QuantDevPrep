#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

// Finds out for every price how many steps it takes until a higher one comes.
class WaitTracker {
public:
    struct Finished {
        std::size_t index;
        int steps;

        bool operator==(const Finished&) const = default;
    };

    // Returns the prices that were waiting for this one, the newest one first.
    std::vector<Finished> add(int price) {
        std::vector<Finished> finished;
        while (!waiting_.empty() && waiting_.back().price < price) {
            const std::size_t index = waiting_.back().index;
            finished.push_back({index, static_cast<int>(count_ - index)});
            longest_ = std::max(longest_, finished.back().steps);
            waiting_.pop_back();
        }
        waiting_.push_back({count_++, price});
        return finished;
    }

    int longest() const { return longest_; }
    std::size_t waiting() const { return waiting_.size(); }

private:
    struct Entry {
        std::size_t index;
        int price;
    };

    std::vector<Entry> waiting_;  // from bottom to top, the prices never rise
    std::size_t count_ = 0;
    int longest_ = -1;
};

inline std::vector<int> waits(const std::vector<int>& prices) {
    WaitTracker tracker;
    std::vector<int> result(prices.size(), -1);
    for (const int price : prices)
        for (const auto& [index, steps] : tracker.add(price)) result[index] = steps;
    return result;
}

// The longest time that a price had to wait for a higher one, or -1
inline int report(const std::vector<int>& prices) {
    WaitTracker tracker;
    for (const int price : prices) tracker.add(price);
    return tracker.longest();
}
