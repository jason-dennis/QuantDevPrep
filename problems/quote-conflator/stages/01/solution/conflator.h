#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <unordered_map>

using SymbolId = std::uint32_t;

struct Quote {
    std::int64_t bid;
    std::int64_t ask;

    friend bool operator==(const Quote&, const Quote&) = default;
};

struct Update {
    SymbolId symbol;
    Quote quote;
};

class Conflator {
public:
    void publish(SymbolId symbol, const Quote& quote) {
        const auto [it, is_new] = latest_.insert_or_assign(symbol, quote);
        if (is_new) order_.push_back(symbol);
    }

    std::optional<Update> poll() {
        if (order_.empty()) return std::nullopt;
        const SymbolId symbol = order_.front();
        order_.pop_front();
        const Update update{symbol, latest_.at(symbol)};
        latest_.erase(symbol);
        return update;
    }

    std::size_t pending() const { return order_.size(); }

private:
    std::unordered_map<SymbolId, Quote> latest_;
    std::deque<SymbolId> order_;  // every waiting symbol once
};
