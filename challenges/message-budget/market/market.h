#pragma once
#include <cstdint>

// The exchange accepts at most kBudget messages in any kWindow milliseconds.
inline constexpr int kBudget = 20;
inline constexpr int kWindow = 1'000;

inline constexpr int kNothing = -1;

enum class Kind { New, Cancel };

struct Request {
    int id;         // 0, 1, 2, ... in the order in which they arrive
    Kind kind;
    int order;      // for Cancel: the id of the New request that should be cancelled. Otherwise -1
    double value;   // what it is worth if you send it at once
    double patience;  // after this many milliseconds, only 37 % of the value is left, then 37 % of that, and so on
};
