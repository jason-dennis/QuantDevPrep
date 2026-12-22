#pragma once
#include <cstddef>
#include <list>
#include <optional>
#include <unordered_map>
#include <utility>

template <class K, class V>
class Cache {
public:
    explicit Cache(std::size_t capacity) : capacity_(capacity) {}

    void put(const K& key, V value) {
        if (capacity_ == 0) return;
        if (const auto it = index_.find(key); it != index_.end()) {
            it->second->value = std::move(value);
            touch(it->second);
            return;
        }
        if (entries_.size() == capacity_) {
            index_.erase(entries_.back().key);
            entries_.pop_back();
        }
        entries_.push_front({key, std::move(value)});
        index_.emplace(key, entries_.begin());
    }

    std::optional<V> get(const K& key) {
        const auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        touch(it->second);
        return it->second->value;
    }

    std::size_t size() { return entries_.size(); }

private:
    struct Entry {
        K key;
        V value;
    };
    using Position = typename std::list<Entry>::iterator;

    void touch(Position entry) { entries_.splice(entries_.begin(), entries_, entry); }

    std::size_t capacity_;
    std::list<Entry> entries_;  // most recently used first
    std::unordered_map<K, Position> index_;
};
