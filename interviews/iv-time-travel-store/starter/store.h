#pragma once
#include <cstdint>
#include <optional>
#include <string>

class Store {
public:
    // From this time on, the key has this value.
    void set(const std::string& key, const std::string& value, std::int64_t time) {
        (void)key;
        (void)value;
        (void)time;
    }

    // From this time on, the key has no value.
    void erase(const std::string& key, std::int64_t time) {
        (void)key;
        (void)time;
    }

    // The value at this time
    std::optional<std::string> get(const std::string& key, std::int64_t time) const {
        (void)key;
        (void)time;
        return std::nullopt;
    }
};
