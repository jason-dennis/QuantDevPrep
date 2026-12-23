#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

struct Entry {
    std::string symbol;
    int price;  // in cents, larger than 0
};

class PriceBoard {
public:
    // Sets the price of a symbol. A new symbol is added at the end.
    void set(const std::string& symbol, int price) {
        const std::string name = symbol;
        std::map<int, std::shared_ptr<const Listener>> listeners;
        {
            const std::lock_guard lock(mutex_);
            store(name, price);
            listeners = listeners_;
        }
        // Without the lock, because a listener may use the board.
        for (const auto& [id, listener] : listeners)
            if (is_subscribed(id)) (*listener)(name, price);
    }

    // The price, or 0 for an unknown symbol
    int price(std::string_view symbol) const {
        const std::lock_guard lock(mutex_);
        const auto found = index_.find(std::string(symbol));
        return found == index_.end() ? 0 : entries_[found->second].price;
    }

    // Removes a symbol. Returns whether it was there.
    bool remove(std::string_view symbol) {
        const std::lock_guard lock(mutex_);
        const auto found = index_.find(std::string(symbol));
        if (found == index_.end()) return false;
        const std::size_t position = found->second;
        index_.erase(found);
        entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(position));
        // All entries behind it have moved one place forward.
        for (std::size_t i = position; i < entries_.size(); ++i) index_[entries_[i].symbol] = i;
        return true;
    }

    // The symbol with the highest price, or an empty text. If several have it, the first one.
    std::string most_expensive() const {
        const std::lock_guard lock(mutex_);
        const auto best = std::ranges::max_element(entries_, {}, &Entry::price);
        return best == entries_.end() ? "" : best->symbol;
    }

    // The average price, rounded down, or 0 if there are no prices
    int average() const {
        const std::lock_guard lock(mutex_);
        if (entries_.empty()) return 0;
        std::int64_t sum = 0;
        for (const Entry& entry : entries_) sum += entry.price;
        return static_cast<int>(sum / static_cast<std::int64_t>(entries_.size()));
    }

    // The last `count` symbols, the newest one first
    std::vector<std::string> newest(std::size_t count) const {
        const std::lock_guard lock(mutex_);
        std::vector<std::string> result;
        for (std::size_t i = entries_.size(); i > 0 && result.size() < count; --i)
            result.push_back(entries_[i - 1].symbol);
        return result;
    }

    std::size_t size() const {
        const std::lock_guard lock(mutex_);
        return entries_.size();
    }

    using Listener = std::function<void(const std::string& symbol, int price)>;

    // The listener is called after every set. Returns its number.
    int subscribe(Listener listener) {
        const std::lock_guard lock(mutex_);
        listeners_.emplace(next_id_, std::make_shared<const Listener>(std::move(listener)));
        return next_id_++;
    }

    bool unsubscribe(int id) {
        std::shared_ptr<const Listener> old;  // is destroyed without the lock
        const std::lock_guard lock(mutex_);
        const auto found = listeners_.find(id);
        if (found == listeners_.end()) return false;
        old = std::move(found->second);
        listeners_.erase(found);
        return true;
    }

private:
    void store(const std::string& symbol, int price) {
        const auto [found, is_new] = index_.try_emplace(symbol, entries_.size());
        if (is_new)
            entries_.push_back({symbol, price});
        else
            entries_[found->second].price = price;
    }

    bool is_subscribed(int id) const {
        const std::lock_guard lock(mutex_);
        return listeners_.contains(id);
    }

    mutable std::mutex mutex_;

    std::vector<Entry> entries_;
    // Positions and not addresses, because the vector moves its elements.
    std::unordered_map<std::string, std::size_t> index_;
    // The shared pointer keeps a function alive that removes itself while it is running.
    std::map<int, std::shared_ptr<const Listener>> listeners_;
    int next_id_ = 0;
};
