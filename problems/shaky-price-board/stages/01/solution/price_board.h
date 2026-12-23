#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Entry {
    std::string symbol;
    int price;  // in cents, larger than 0
};

class PriceBoard {
public:
    // Sets the price of a symbol. A new symbol is added at the end.
    void set(const std::string& symbol, int price) {
        const auto [found, is_new] = index_.try_emplace(symbol, entries_.size());
        if (is_new)
            entries_.push_back({symbol, price});
        else
            entries_[found->second].price = price;
    }

    // The price, or 0 for an unknown symbol
    int price(std::string_view symbol) const {
        const auto found = index_.find(std::string(symbol));
        return found == index_.end() ? 0 : entries_[found->second].price;
    }

    // Removes a symbol. Returns whether it was there.
    bool remove(std::string_view symbol) {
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
        const auto best = std::ranges::max_element(entries_, {}, &Entry::price);
        return best == entries_.end() ? "" : best->symbol;
    }

    // The average price, rounded down, or 0 if there are no prices
    int average() const {
        if (entries_.empty()) return 0;
        std::int64_t sum = 0;
        for (const Entry& entry : entries_) sum += entry.price;
        return static_cast<int>(sum / static_cast<std::int64_t>(entries_.size()));
    }

    // The last `count` symbols, the newest one first
    std::vector<std::string> newest(std::size_t count) const {
        std::vector<std::string> result;
        for (std::size_t i = entries_.size(); i > 0 && result.size() < count; --i)
            result.push_back(entries_[i - 1].symbol);
        return result;
    }

    std::size_t size() const { return entries_.size(); }

private:
    std::vector<Entry> entries_;
    // Positions and not addresses, because the vector moves its elements.
    std::unordered_map<std::string, std::size_t> index_;
};
