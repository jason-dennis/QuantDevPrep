#pragma once
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <list>
#include <set>
#include <unordered_map>
#include <vector>

enum class Side { Buy, Sell };

struct Result {
    int price = 0;
    int volume = 0;
    bool operator==(const Result&) const = default;
};

class Auction {
public:
    explicit Auction(int reference) : reference_(reference) {}

    bool add(int id, Side side, int price, int quantity) {
        if (places_.contains(id)) return false;
        orders_.push_back({id, side, price, quantity});
        places_[id] = std::prev(orders_.end());
        return true;
    }

    bool cancel(int id) {
        const auto found = places_.find(id);
        if (found == places_.end()) return false;
        orders_.erase(found->second);
        places_.erase(found);
        return true;
    }

    Result indicate() const {
        std::set<int> prices;
        for (const Order& order : orders_) prices.insert(order.price);
        Result best;
        int best_rest = 0;
        for (const int price : prices) {
            int buy = 0, sell = 0;
            for (const Order& order : orders_)
                if (accepts(order, price)) (order.side == Side::Buy ? buy : sell) += order.quantity;
            const int volume = std::min(buy, sell), rest = std::abs(buy - sell);
            if (volume == 0 || volume < best.volume) continue;
            if (volume == best.volume) {
                if (rest > best_rest) continue;
                // The prices come from low to high, so on a tie the lower one stays.
                if (rest == best_rest && std::abs(price - reference_) >= std::abs(best.price - reference_)) continue;
            }
            best = {price, volume};
            best_rest = rest;
        }
        return best;
    }

private:
    struct Order {
        int id;
        Side side;
        int price;
        int quantity;
    };

    static bool accepts(const Order& order, int price) {
        return order.side == Side::Buy ? order.price >= price : order.price <= price;
    }

    int reference_;
    std::list<Order> orders_;  // the oldest first
    std::unordered_map<int, std::list<Order>::iterator> places_;
};
