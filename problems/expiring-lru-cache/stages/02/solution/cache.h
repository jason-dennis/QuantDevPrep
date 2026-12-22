#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <utility>

template <class K, class V>
class Cache {
public:
    using Clock = std::function<std::int64_t()>;  // milliseconds
    explicit Cache(std::size_t capacity) : capacity_(capacity) {}
    Cache(std::size_t capacity, Clock clock) : capacity_(capacity), clock_(std::move(clock)) {}

    void put(const K& key, V value) {
        store(key, std::move(value), std::nullopt);
    }

    void put(const K& key, V value, std::int64_t ttl) { store(key, std::move(value), ttl); }

    std::optional<V> get(const K& key) {
        drop_expired();
        const auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        entries_.splice(entries_.begin(), entries_, it->second);
        return it->second->value;
    }

    std::size_t size() {
        drop_expired();
        return entries_.size();
    }

private:
    struct Entry;
    using Position = typename std::list<Entry>::iterator;
    using Expiries = std::multimap<std::int64_t, Position>;
    struct Entry {
        K key;
        V value;
        typename Expiries::iterator expiry;  // end() if it never expires
    };

    void store(const K& key, V value, std::optional<std::int64_t> ttl) {
        drop_expired();
        if (const auto it = index_.find(key); it != index_.end()) remove(it->second);
        if (capacity_ == 0) return;
        if (entries_.size() == capacity_) remove(std::prev(entries_.end()));
        entries_.push_front({key, std::move(value), expiries_.end()});
        const Position entry = entries_.begin();
        index_.emplace(key, entry);
        if (ttl) entry->expiry = expiries_.emplace(clock_() + *ttl, entry);
    }

    void remove(Position entry) {
        if (entry->expiry != expiries_.end()) expiries_.erase(entry->expiry);
        index_.erase(entry->key);
        entries_.erase(entry);
    }

    void drop_expired() {
        if (expiries_.empty()) return;
        const std::int64_t now = clock_();
        while (!expiries_.empty() && expiries_.begin()->first <= now) remove(expiries_.begin()->second);
    }

    std::size_t capacity_;
    Clock clock_;
    std::list<Entry> entries_;  // most recently used first
    std::unordered_map<K, Position> index_;
    Expiries expiries_;         // soonest first
};
