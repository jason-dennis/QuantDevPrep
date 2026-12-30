#pragma once
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>

class Store {
public:
    void set(const std::string& key, const std::string& value, std::int64_t time) { change(key, time, value); }
    void erase(const std::string& key, std::int64_t time) { change(key, time, std::nullopt); }

    std::optional<std::string> get(const std::string& key, std::int64_t time) const {
        const auto found = keys_.find(key);
        return found == keys_.end() ? std::nullopt : at(found->second, time);
    }

private:
    // Each change with its time. Without a value, the key was erased.
    using Versions = std::map<std::int64_t, std::optional<std::string>>;

    static std::optional<std::string> at(const Versions& versions, std::int64_t time) {
        const auto after = versions.upper_bound(time);
        return after == versions.begin() ? std::nullopt : std::prev(after)->second;
    }

    void change(const std::string& key, std::int64_t time, std::optional<std::string> value) {
        keys_[key][time] = std::move(value);
    }

    std::unordered_map<std::string, Versions> keys_;
};
