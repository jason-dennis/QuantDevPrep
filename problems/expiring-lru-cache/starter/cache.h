#pragma once
#include <cstddef>
#include <optional>

template <class K, class V>
class Cache {
public:
    // capacity: the largest number of entries. 0 is allowed.
    explicit Cache(std::size_t capacity) { (void)capacity; }

    // Stores a value or replaces the old one. If the cache is full and the key is new,
    // the least recently used entry is removed.
    void put(const K& key, V value) {
        (void)key;
        (void)value;
    }

    // A copy of the value, or nullopt. Finding an entry counts as using it.
    std::optional<V> get(const K& key) {
        (void)key;
        return std::nullopt;
    }

    // The number of entries.
    std::size_t size() { return 0; }
};
