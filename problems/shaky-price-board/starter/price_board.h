#pragma once
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Entry {
    std::string symbol;
    int price;  // in cents, larger than 0
};

// This class has several mistakes.
class PriceBoard {
public:
    // Sets the price of a symbol. A new symbol is added at the end.
    void set(const std::string& symbol, int price) {
        if (index_.count(symbol)) {
            index_[symbol]->price = price;
            return;
        }
        entries_.push_back({symbol, price});
        index_[symbol] = &entries_.back();
    }

    // The price, or 0 for an unknown symbol
    int price(std::string_view symbol) { return index_[symbol]->price; }

    // Removes a symbol. Returns whether it was there.
    bool remove(std::string_view symbol) {
        for (auto it = entries_.begin(); it != entries_.end(); ++it) {
            if (it->symbol == symbol) {
                entries_.erase(it);
                index_.erase(symbol);
            }
        }
        return false;
    }

    // The symbol with the highest price, or an empty text. If several have it, the first one.
    const std::string& most_expensive() const {
        std::string best;
        int highest = 0;
        for (Entry entry : entries_) {
            if (entry.price >= highest) {
                highest = entry.price;
                best = entry.symbol;
            }
        }
        return best;
    }

    // The average price, rounded down, or 0 if there are no prices
    int average() const {
        int sum = 0;
        for (const Entry& entry : entries_) sum += entry.price;
        return sum / entries_.size();
    }

    // The last `count` symbols, the newest one first
    std::vector<std::string> newest(std::size_t count) const {
        std::vector<std::string> result;
        for (std::size_t i = entries_.size() - 1; i >= entries_.size() - count; --i)
            result.push_back(entries_[i].symbol);
        return result;
    }

    std::size_t size() const { return entries_.size(); }

private:
    std::vector<Entry> entries_;
    std::unordered_map<std::string_view, Entry*> index_;
};
