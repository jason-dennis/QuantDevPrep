#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct EventWeight {
    char code;
    std::uint32_t weight;

    bool operator==(const EventWeight&) const = default;
};

// All numbers x with low <= x < high.
struct Interval {
    double low;
    double high;
};

class EventCoder {
public:
    explicit EventCoder(std::vector<EventWeight> table) : table_(std::move(table)) {
        if (table_.empty()) throw std::invalid_argument("EventCoder: empty table");
        index_.fill(-1);
        std::uint64_t total = 0;
        for (std::size_t i = 0; i < table_.size(); ++i) {
            int& index = index_[static_cast<unsigned char>(table_[i].code)];
            if (table_[i].weight == 0) throw std::invalid_argument("EventCoder: weight 0");
            if (index != -1) throw std::invalid_argument("EventCoder: code used twice");
            index = static_cast<int>(i);
            starts_.push_back(static_cast<std::uint32_t>(total));
            total += table_[i].weight;
            if (total > kMaxTotal) throw std::invalid_argument("EventCoder: weights too large");
        }
        total_ = static_cast<std::uint32_t>(total);
    }

    Interval encode(std::string_view events) const {
        Interval interval{0.0, 1.0};
        for (const char c : events) interval = part(interval, index_of(c));
        return interval;
    }

    std::string decode(double value, std::size_t count) const {
        if (!(value >= 0.0 && value < 1.0)) throw std::invalid_argument("EventCoder: value");
        std::string events;
        events.reserve(count);
        Interval interval{0.0, 1.0};
        while (events.size() < count) {
            // The same steps as in encode, so the limits are rounded the same way.
            std::size_t i = 0;
            while (i + 1 < table_.size() && value >= part(interval, i).high) ++i;
            interval = part(interval, i);
            events.push_back(table_[i].code);
        }
        return events;
    }

private:
    static constexpr std::uint64_t kMaxTotal = 65'535;

    std::size_t index_of(char code) const {
        const int index = index_[static_cast<unsigned char>(code)];
        if (index == -1) throw std::invalid_argument("EventCoder: unknown event");
        return static_cast<std::size_t>(index);
    }

    // The part of the interval that belongs to entry i of the table.
    Interval part(const Interval& whole, std::size_t i) const {
        const double width = whole.high - whole.low;
        const std::uint32_t end = starts_[i] + table_[i].weight;
        return {whole.low + width * starts_[i] / total_,
                end == total_ ? whole.high : whole.low + width * end / total_};
    }

    std::vector<EventWeight> table_;
    std::vector<std::uint32_t> starts_;  // sum of all weights before the entry
    std::array<int, 256> index_;         // code -> position in table_, or -1
    std::uint32_t total_ = 0;
};
