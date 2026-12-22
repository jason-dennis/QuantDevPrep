#pragma once
#include <cstddef>

#include "block.h"

namespace detail {

// A block inside the circle, or nullptr if the list has an end.
inline const Block* meeting_point(const Block* head) {
    const Block* slow = head;
    const Block* fast = head;
    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) return slow;
    }
    return nullptr;
}

}  // namespace detail

inline bool has_circle(const Block* head) { return detail::meeting_point(head) != nullptr; }

struct ListReport {
    std::size_t blocks = 0;                // different blocks in the list
    std::size_t circle_length = 0;         // 0 if there is no circle
    const Block* circle_start = nullptr;   // the first block that comes twice
};

inline ListReport inspect(const Block* head) {
    ListReport report;
    const Block* inside = detail::meeting_point(head);
    if (!inside) {
        for (const Block* b = head; b; b = b->next) ++report.blocks;
        return report;
    }
    // From the head and from the meeting point, it is the same distance to the
    // start of the circle, if we ignore complete rounds.
    const Block* start = head;
    while (start != inside) {
        start = start->next;
        inside = inside->next;
        ++report.blocks;
    }
    const Block* b = start;
    do {
        b = b->next;
        ++report.circle_length;
    } while (b != start);
    report.circle_start = start;
    report.blocks += report.circle_length;
    return report;
}
