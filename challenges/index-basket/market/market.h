#pragma once
#include <vector>

// A new price. All prices are whole cents.
struct PriceUpdate {
    int stock;  // the number of the stock, or -1 for the index itself
    int price;
};

inline constexpr int kIndex = -1;
inline constexpr int kMaxPosition = 100;
// What one unit of the position costs for each change, in cents: index and stocks together
inline constexpr double kCost = 30;
