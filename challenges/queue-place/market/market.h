#pragma once

// One moment. You want to buy one piece. The spread is always one tick.
struct View {
    int bid;       // the best price of the buyers, in ticks. At the beginning of a task, it is 0
    int bid_size;  // how many pieces wait at this price. Your own piece is included
    int ask_size;  // how many pieces are offered one tick higher
    int ahead;     // how many pieces are before you in the queue, or -1 if you have no order
    int left;      // how many events there are until the end of the task
};

enum class Action {
    Wait,  // do nothing: an order keeps its place
    Join,  // go to the end of the queue at the best bid. An old order is cancelled first
    Take   // buy now, one tick higher than the bid
};

inline constexpr int kEvents = 250;       // the length of a task
inline constexpr double kTakeFee = 0.1;   // in ticks, only for Take
inline constexpr double kTooLate = 1;     // in ticks, on top of a Take, if you still have nothing at the end
