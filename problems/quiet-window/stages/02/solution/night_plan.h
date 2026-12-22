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
