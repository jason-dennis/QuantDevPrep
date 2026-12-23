#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>

struct Stats {
    std::int64_t trades = 0;
    std::int64_t volume = 0;  // sum of all quantities
    std::int64_t value = 0;   // sum of price times quantity
    std::int64_t low = 0;
    std::int64_t high = 0;

    bool operator==(const Stats&) const = default;
};

struct Summary {
    std::map<std::string, Stats, std::less<>> symbols;
    std::size_t bad_lines = 0;

    bool operator==(const Summary&) const = default;
};

namespace detail {

// Reads 1 to max_digits digits. Returns -1 if there is anything else.
inline std::int64_t parse_digits(std::string_view text, std::size_t max_digits) {
    if (text.empty() || text.size() > max_digits) return -1;
    std::int64_t value = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') return -1;
        value = value * 10 + (c - '0');
    }
    return value;
}

// The price in units of 1/10000, or -1 if the text is not a valid price.
inline std::int64_t parse_price(std::string_view text) {
    const std::size_t point = text.find('.');
    const std::int64_t whole = parse_digits(text.substr(0, point), 6);
    if (whole < 0) return -1;
    if (point == std::string_view::npos) return whole * 10'000;
    const std::string_view after = text.substr(point + 1);
    std::int64_t decimals = parse_digits(after, 4);
    if (decimals < 0) return -1;
    for (std::size_t i = after.size(); i < 4; ++i) decimals *= 10;
    return whole * 10'000 + decimals;
}

inline bool add_line(std::string_view line, Summary& summary) {
    const std::size_t first = line.find(';');
    if (first == 0 || first == std::string_view::npos) return false;
    const std::size_t second = line.find(';', first + 1);
    if (second == std::string_view::npos) return false;
    const std::int64_t price = parse_price(line.substr(first + 1, second - first - 1));
    const std::int64_t quantity = parse_digits(line.substr(second + 1), 6);
    if (price <= 0 || quantity <= 0) return false;

    const std::string_view symbol = line.substr(0, first);
    auto entry = summary.symbols.find(symbol);
    if (entry == summary.symbols.end())
        entry = summary.symbols.emplace(std::string(symbol), Stats{0, 0, 0, price, price}).first;
    Stats& stats = entry->second;
    ++stats.trades;
    stats.volume += quantity;
    stats.value += price * quantity;
    stats.low = std::min(stats.low, price);
    stats.high = std::max(stats.high, price);
    return true;
}

}  // namespace detail

inline Summary summarize(std::string_view text) {
    Summary summary;
    while (!text.empty()) {
        const std::size_t end = std::min(text.find('\n'), text.size());
        if (!detail::add_line(text.substr(0, end), summary)) ++summary.bad_lines;
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return summary;
}
