#pragma once
#include <cstdint>
#include <string_view>
#include <vector>

// One row of the table: an event and how common it is.
struct EventWeight {
    // The character that stands for the event, for example 'N'
    char code;
    // A larger weight means a more common event.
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
    // table: all events that can appear in a message, in a fixed order
    explicit EventCoder(std::vector<EventWeight> table) { (void)table; }

    // events: the message, one character per event
    Interval encode(std::string_view events) const {
        (void)events;
        return {0.0, 0.0};
    }
};
