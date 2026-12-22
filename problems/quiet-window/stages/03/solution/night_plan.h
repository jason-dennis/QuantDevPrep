#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

using Minutes = std::int64_t;

class NightPlan {
public:
    explicit NightPlan(Minutes length) : length_(length) {}

    bool add(const std::string& name, Minutes start, Minutes end) {
        if (start < 0 || start >= end || end > length_ || starts_.contains(name)) return false;
        const auto next = jobs_.lower_bound(start);
        if (next != jobs_.end() && next->first < end) return false;
        if (next != jobs_.begin() && std::prev(next)->second > start) return false;
        jobs_.emplace_hint(next, start, end);
        starts_.emplace(name, start);
        return true;
    }

    bool remove(const std::string& name) {
        const auto found = starts_.find(name);
        if (found == starts_.end()) return false;
        jobs_.erase(found->second);
        starts_.erase(found);
        return true;
    }

    // Every job that may be shifted joins the gaps on both of its sides.
    Minutes longest_quiet(std::size_t shifts = 0) const {
        const std::vector<Minutes> gap = gaps();
        const std::size_t joined = std::min(shifts, gap.size() - 1) + 1;
        Minutes sum = 0;
        Minutes longest = 0;
        for (std::size_t i = 0; i < gap.size(); ++i) {
            sum += gap[i];
            if (i >= joined) sum -= gap[i - joined];
            longest = std::max(longest, sum);
        }
        return longest;
    }

    Minutes longest_quiet_with_one_move() const {
        const std::vector<Minutes> gap = gaps();
        // For job i, the gap before it is gap[i] and the one after it is gap[i + 1].
        // The best other gap is on the left or on the right of these two.
        std::vector<Minutes> best_right(gap.size() + 1, 0);
        for (std::size_t i = gap.size(); i-- > 0;) best_right[i] = std::max(best_right[i + 1], gap[i]);

        Minutes longest = gap[0];
        Minutes best_left = 0;
        std::size_t i = 0;
        for (const auto& [start, end] : jobs_) {
            const Minutes around = gap[i] + gap[i + 1];
            const Minutes job = end - start;
            const bool fits = std::max(best_left, best_right[i + 2]) >= job;
            longest = std::max(longest, fits ? around + job : around);
            best_left = std::max(best_left, gap[i]);
            ++i;
        }
        return longest;
    }

private:
    // The free time before every job and after the last one
    std::vector<Minutes> gaps() const {
        std::vector<Minutes> result;
        result.reserve(jobs_.size() + 1);
        Minutes free_since = 0;
        for (const auto& [start, end] : jobs_) {
            result.push_back(start - free_since);
            free_since = end;
        }
        result.push_back(length_ - free_since);
        return result;
    }

    const Minutes length_;
    std::map<Minutes, Minutes> jobs_;                 // start -> end, never overlapping
    std::unordered_map<std::string, Minutes> starts_;  // name -> start
};
