#pragma once
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class Store {
public:
    void set(const std::string& key, const std::string& value, std::int64_t time) { change(key, time, value); }
    void erase(const std::string& key, std::int64_t time) { change(key, time, std::nullopt); }

    std::optional<std::string> get(const std::string& key, std::int64_t time) const {
        const auto found = keys_.find(key);
        return found == keys_.end() ? std::nullopt : at(found->second, time);
    }

    std::vector<std::string> keys(const std::string& prefix, std::int64_t time) const {
        std::vector<std::string> result;
        // All keys with this prefix are next to each other.
        for (auto i = keys_.lower_bound(prefix); i != keys_.end() && i->first.starts_with(prefix); ++i)
            if (at(i->second, time)) result.push_back(i->first);
        return result;
    }

    std::vector<std::pair<std::int64_t, std::optional<std::string>>> history(const std::string& key) const {
        const auto found = keys_.find(key);
        if (found == keys_.end()) return {};
        return {found->second.begin(), found->second.end()};
    }

    void begin() { open_.push_back(undo_.size()); }

    bool commit() {
        if (open_.empty()) return false;
        // The group around this one can still take everything back.
        open_.pop_back();
        if (open_.empty()) undo_.clear();
        return true;
    }

    bool rollback() {
        if (open_.empty()) return false;
        // The last change first, so that the oldest state wins.
        for (; undo_.size() > open_.back(); undo_.pop_back()) {
            Undo& u = undo_.back();
            const auto found = keys_.find(u.key);
            if (u.existed) found->second[u.time] = std::move(u.value);
            else found->second.erase(u.time);
            if (found->second.empty()) keys_.erase(found);
        }
        open_.pop_back();
        return true;
    }

    void forget(std::int64_t time) {
        for (auto i = keys_.begin(); i != keys_.end();) {
            Versions& versions = i->second;
            // The last change until this time is still the value at this time.
            auto keep = versions.upper_bound(time);
            if (keep != versions.begin()) --keep;
            versions.erase(versions.begin(), keep);
            // Before the first change, there is no value anyway.
            if (!versions.empty() && versions.begin()->first <= time && !versions.begin()->second) versions.erase(versions.begin());
            i = versions.empty() ? keys_.erase(i) : std::next(i);
        }
    }

private:
    // Each change with its time. Without a value, the key was erased.
    using Versions = std::map<std::int64_t, std::optional<std::string>>;

    struct Undo {
        std::string key;
        std::int64_t time;
        bool existed;
        std::optional<std::string> value;
    };

    static std::optional<std::string> at(const Versions& versions, std::int64_t time) {
        const auto after = versions.upper_bound(time);
        return after == versions.begin() ? std::nullopt : std::prev(after)->second;
    }

    void change(const std::string& key, std::int64_t time, std::optional<std::string> value) {
        Versions& versions = keys_[key];
        if (!open_.empty()) {
            const auto old = versions.find(time);
            const bool existed = old != versions.end();
            undo_.push_back({key, time, existed, existed ? old->second : std::nullopt});
        }
        versions[time] = std::move(value);
    }

    std::map<std::string, Versions> keys_;
    std::vector<Undo> undo_;
    std::vector<std::size_t> open_;  // how long undo_ was at the beginning of each group
};
