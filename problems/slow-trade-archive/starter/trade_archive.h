#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct Trade {
    std::string symbol;
    std::int64_t time;
    std::int64_t price;
    std::int64_t quantity;

    bool operator==(const Trade&) const = default;
};

// This code is correct, but slow.
class TradeArchive {
public:
    std::vector<Trade> data;

    TradeArchive(std::vector<Trade> d) {
        for (size_t i = 0; i < d.size(); i++) data.push_back(d[i]);
    }

    // all trades of the symbol with from <= time <= to
    std::vector<Trade> find(std::string symbol, std::int64_t from, std::int64_t to) {
        std::vector<Trade> tmp = data;
        std::stable_sort(tmp.begin(), tmp.end(), [](Trade a, Trade b) { return a.time < b.time; });
        std::vector<Trade> result;
        for (size_t i = 0; i < tmp.size(); i++) {
            Trade t = tmp[i];
            if (t.symbol == symbol) {
                if (t.time >= from) {
                    if (t.time <= to) {
                        result.push_back(t);
                    }
                }
            }
        }
        return result;
    }

    // sum of all quantities
    std::int64_t volume(std::string symbol, std::int64_t from, std::int64_t to) {
        std::int64_t v = 0;
        for (size_t i = 0; i < find(symbol, from, to).size(); i++) {
            v = v + find(symbol, from, to)[i].quantity;
        }
        return v;
    }
};
