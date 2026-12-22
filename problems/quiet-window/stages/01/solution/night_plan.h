#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>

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

    Minutes longest_quiet() const {
        Minutes longest = 0;
        Minutes free_since = 0;
        for (const auto& [start, end] : jobs_) {
            longest = std::max(longest, start - free_since);
            free_since = end;
        }
        return std::max(longest, length_ - free_since);
    }

private:
    const Minutes length_;
    std::map<Minutes, Minutes> jobs_;                 // start -> end, never overlapping
    std::unordered_map<std::string, Minutes> starts_;  // name -> start
};
