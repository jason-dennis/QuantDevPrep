#pragma once
#include <cstddef>
#include <optional>

template <class K, class V>
class Cache {
public:
    explicit Cache(std::size_t capacity) { (void)capacity; }

    void put(const K& key, V value) {
        (void)key;
        (void)value;
    }

    std::optional<V> get(const K& key) {
        (void)key;
        return std::nullopt;
    }

    std::size_t size() { return 0; }
};
