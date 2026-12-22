#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

struct Trade {
    std::string symbol;
    std::int64_t time;
    std::int64_t price;
    std::int64_t quantity;

    bool operator==(const Trade&) const = default;
};

class TradeArchive {
public:
    explicit TradeArchive(std::vector<Trade> trades) {
        std::stable_sort(trades.begin(), trades.end(),
                         [](const Trade& a, const Trade& b) { return a.time < b.time; });
        for (Trade& t : trades) add(std::move(t));
    }

    void add(Trade trade) {
        Series& series = by_symbol_[trade.symbol];
        const std::size_t at = series.first_after(trade.time);
        // Usually this is the end, and then there is nothing to move.
        const std::int64_t before = series.volume_before[at];
        series.volume_before.insert(series.volume_before.begin() + static_cast<std::ptrdiff_t>(at), before);
        for (std::size_t i = at + 1; i < series.volume_before.size(); ++i)
            series.volume_before[i] += trade.quantity;
        series.trades.insert(series.trades.begin() + static_cast<std::ptrdiff_t>(at), std::move(trade));
    }

    // All trades of the symbol with from <= time <= to
    std::vector<Trade> find(const std::string& symbol, std::int64_t from, std::int64_t to) const {
        const auto found = by_symbol_.find(symbol);
        if (found == by_symbol_.end()) return {};
        const auto [first, last] = found->second.range(from, to);
        const auto begin = found->second.trades.begin();
        return {begin + static_cast<std::ptrdiff_t>(first), begin + static_cast<std::ptrdiff_t>(last)};
    }

    // Sum of all quantities
    std::int64_t volume(const std::string& symbol, std::int64_t from, std::int64_t to) const {
        const auto found = by_symbol_.find(symbol);
        return found == by_symbol_.end() ? 0 : found->second.volume(from, to);
    }

    std::vector<std::string> busiest(std::int64_t from, std::int64_t to, std::size_t count) const {
        std::vector<std::pair<std::int64_t, const std::string*>> volumes;
        for (const auto& [symbol, series] : by_symbol_)
            if (const std::int64_t v = series.volume(from, to); v > 0) volumes.emplace_back(-v, &symbol);
        count = std::min(count, volumes.size());
        std::partial_sort(volumes.begin(), volumes.begin() + static_cast<std::ptrdiff_t>(count), volumes.end(),
                          [](const auto& a, const auto& b) {
                              return a.first != b.first ? a.first < b.first : *a.second < *b.second;
                          });
        std::vector<std::string> result;
        for (std::size_t i = 0; i < count; ++i) result.push_back(*volumes[i].second);
        return result;
    }

private:
    // All trades of one symbol, ordered by time
    struct Series {
        std::vector<Trade> trades;
        std::vector<std::int64_t> volume_before{0};  // of the first i trades

        std::size_t first_after(std::int64_t time) const {
            const auto it = std::upper_bound(trades.begin(), trades.end(), time,
                                             [](std::int64_t t, const Trade& trade) { return t < trade.time; });
            return static_cast<std::size_t>(it - trades.begin());
        }

        std::pair<std::size_t, std::size_t> range(std::int64_t from, std::int64_t to) const {
            const auto it = std::lower_bound(trades.begin(), trades.end(), from,
                                             [](const Trade& trade, std::int64_t t) { return trade.time < t; });
            const auto first = static_cast<std::size_t>(it - trades.begin());
            return {first, std::max(first, first_after(to))};
        }

        std::int64_t volume(std::int64_t from, std::int64_t to) const {
            const auto [first, last] = range(from, to);
            return volume_before[last] - volume_before[first];
        }
    };

    std::map<std::string, Series> by_symbol_;
};
