#pragma once
#include <cstdint>

// The exchange sends each packet on two lines, A and B. Something is missing, so
// everything after it has to wait.
struct Gap {
    std::int64_t time;       // now, in microseconds
    std::int64_t missing;    // the number of the packet that everybody waits for
    std::int64_t since;      // when the first packet after it arrived
    int waiting;             // how many packets have already arrived and wait for it
    std::int64_t last_a;     // the highest number that has arrived on line A
    std::int64_t last_b;     // and on line B
    std::int64_t time_a;     // when the last packet arrived on line A
    std::int64_t time_b;     // and on line B
    bool asked;              // whether you have already asked and this packet will come
};

enum class Action {
    Wait,  // maybe it still comes
    Ask,   // the exchange sends everything again that is missing until now. This takes some time
    Skip   // go on without it
};

// The costs, in microseconds of delay
inline constexpr double kAskCost = 150;
inline constexpr double kSkipCost = 4'000;
