#pragma once
#include <cstdint>

enum class Side { None, Buy, Sell };

// One moment of the day. All prices are whole ticks. One tick is one cent.
struct Event {
    std::int64_t time;  // in microseconds since the beginning of the day
    int best_bid;       // the highest price at which others buy
    int best_ask;       // the lowest price at which others sell
    Side trade;         // whether somebody has just bought or sold, or None
    int trade_size;     // 0 without a trade
};

// Your two prices until the next event. A size of 0 means no order.
struct Quote {
    int bid = 0;
    int bid_size = 0;
    int ask = 0;
    int ask_size = 0;
};

inline constexpr int kMaxPosition = 500;
inline constexpr int kMaxSize = 100;
inline constexpr double kFee = 0.1;  // in ticks for each piece
