#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// For every price, the number of steps until a higher price, or -1 if none comes.
inline std::vector<int> waits(const std::vector<int>& prices) {
    std::vector<int> result(prices.size(), -1);
    // Prices that are still waiting. From bottom to top, they never rise.
    std::vector<std::size_t> waiting;
    for (std::size_t i = 0; i < prices.size(); ++i) {
        while (!waiting.empty() && prices[waiting.back()] < prices[i]) {
            result[waiting.back()] = static_cast<int>(i - waiting.back());
            waiting.pop_back();
        }
        waiting.push_back(i);
    }
    return result;
}

// The longest time that a price had to wait for a higher one, or -1
inline int report(const std::vector<int>& prices) {
    const std::vector<int> all = waits(prices);
    return all.empty() ? -1 : *std::max_element(all.begin(), all.end());
}
