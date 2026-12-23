#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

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

// This code is right, but slow.
namespace old {

inline std::vector<std::string> split(std::string text, char separator) {
    std::vector<std::string> parts;
    std::string part;
    for (char c : text) {
        if (c == separator) {
            parts.push_back(part);
            part = "";
        } else {
            part = part + c;
        }
    }
    parts.push_back(part);
    return parts;
}

inline bool is_number(std::string text, std::size_t max_digits) {
    if (text.empty() || text.size() > max_digits) return false;
    for (char c : text)
        if (c < '0' || c > '9') return false;
    return true;
}

// The price in units of 1/10000, or 0 if the text is not a valid price.
inline std::int64_t parse_price(std::string text) {
    std::vector<std::string> parts = split(text, '.');
    if (parts.size() > 2 || !is_number(parts[0], 6)) return 0;
    std::string decimals = "0";
    if (parts.size() == 2) {
        if (!is_number(parts[1], 4)) return 0;
        decimals = parts[1];
    }
    while (decimals.size() < 4) decimals = decimals + "0";
    return std::stoll(parts[0]) * 10000 + std::stoll(decimals);
}

struct Trade {
    std::string symbol;
    std::int64_t price;
    std::int64_t quantity;
};

inline Stats calculate(std::vector<Trade> trades, std::string symbol) {
    Stats stats;
    for (Trade trade : trades) {
        if (trade.symbol != symbol) continue;
        stats.low = stats.trades == 0 ? trade.price : std::min(stats.low, trade.price);
        stats.high = std::max(stats.high, trade.price);
        stats.trades = stats.trades + 1;
        stats.volume = stats.volume + trade.quantity;
        stats.value = stats.value + trade.price * trade.quantity;
    }
    return stats;
}

}  // namespace old

inline Summary summarize(std::string_view text) {
    Summary summary;
    std::vector<old::Trade> trades;
    std::stringstream stream{std::string(text)};
    std::string line;
    while (std::getline(stream, line)) {
        std::vector<std::string> fields = old::split(line, ';');
        if (fields.size() != 3 || fields[0].empty() || !old::is_number(fields[2], 6)) {
            summary.bad_lines++;
            continue;
        }
        old::Trade trade{fields[0], old::parse_price(fields[1]), std::stoll(fields[2])};
        if (trade.price == 0 || trade.quantity == 0) {
            summary.bad_lines++;
            continue;
        }
        trades.push_back(trade);
        summary.symbols[trade.symbol] = old::calculate(trades, trade.symbol);
    }
    return summary;
}
