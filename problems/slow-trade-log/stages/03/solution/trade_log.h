#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <thread>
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

inline constexpr std::size_t kMaxLine = 1'000;

inline bool add_line(std::string_view line, Summary& summary) {
    if (line.size() > kMaxLine) return false;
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

// Handles all complete lines. Returns the rest without a line break.
inline std::string_view add_lines(std::string_view text, Summary& summary) {
    for (std::size_t end; (end = text.find('\n')) != std::string_view::npos; text.remove_prefix(end + 1))
        if (!add_line(text.substr(0, end), summary)) ++summary.bad_lines;
    return text;
}

}  // namespace detail

class LogReader {
public:
    // The next piece of the log. It can begin and end anywhere.
    void add(std::string_view piece) {
        if (!rest_.empty()) {
            // First complete the line that has begun in an earlier piece.
            const std::size_t end = piece.find('\n');
            append(piece.substr(0, end));
            if (end == std::string_view::npos) return;
            finish_line();
            piece.remove_prefix(end + 1);
        }
        append(detail::add_lines(piece, summary_));
    }

    // Everything so far. The last line counts even without a line break.
    Summary summary() const {
        LogReader copy = *this;
        if (!copy.rest_.empty()) copy.finish_line();
        return copy.summary_;
    }

private:
    // One character more than the longest valid line is enough to see that it is too long.
    void append(std::string_view text) { rest_ += text.substr(0, detail::kMaxLine + 1 - rest_.size()); }

    void finish_line() {
        if (!detail::add_line(rest_, summary_)) ++summary_.bad_lines;
        rest_.clear();
    }

    Summary summary_;
    std::string rest_;  // the beginning of a line without its end
};

inline Summary summarize(std::string_view text) {
    LogReader reader;
    reader.add(text);
    return reader.summary();
}

namespace detail {

inline void merge(Summary& into, const Summary& from) {
    into.bad_lines += from.bad_lines;
    for (const auto& [symbol, stats] : from.symbols) {
        const auto [entry, is_new] = into.symbols.emplace(symbol, stats);
        if (is_new) continue;
        Stats& sum = entry->second;
        sum.trades += stats.trades;
        sum.volume += stats.volume;
        sum.value += stats.value;
        sum.low = std::min(sum.low, stats.low);
        sum.high = std::max(sum.high, stats.high);
    }
}

}  // namespace detail

inline Summary summarize_parallel(std::string_view text, std::size_t threads) {
    std::vector<Summary> results(threads);
    {
        std::vector<std::thread> workers;
        std::size_t begin = 0;
        for (std::size_t i = 0; i < threads; ++i) {
            // The part ends behind the first line break after its share of the text.
            std::size_t end = std::max(begin, text.size() / threads * (i + 1));
            end = i + 1 == threads ? text.size() : std::min(text.find('\n', end), text.size() - 1) + 1;
            if (begin >= text.size()) break;
            const std::string_view part = text.substr(begin, end - begin);
            workers.emplace_back([part, &result = results[i]] { result = summarize(part); });
            begin = end;
        }
        for (std::thread& worker : workers) worker.join();
    }
    Summary total;
    for (const Summary& result : results) detail::merge(total, result);
    return total;
}
