#pragma once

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
