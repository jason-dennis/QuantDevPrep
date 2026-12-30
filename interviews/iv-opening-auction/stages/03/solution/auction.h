#pragma once
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <list>
#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

enum class Side { Buy, Sell };

struct Result {
    int price = 0;
    int volume = 0;
    bool operator==(const Result&) const = default;
};

struct Fill {
    int id;
    int quantity;
    bool operator==(const Fill&) const = default;
};

class Auction {
public:
    explicit Auction(int reference) : reference_(reference) {}

    bool add(int id, Side side, int price, int quantity) {
        return insert({id, side, price, quantity, false});
    }

    bool add_market(int id, Side side, int quantity) { return insert({id, side, 0, quantity, true}); }

    bool cancel(int id) {
        const auto found = places_.find(id);
        if (found == places_.end()) return false;
        orders_.erase(found->second);
        places_.erase(found);
        return true;
    }

    Result indicate() const {
        std::set<int> prices;
        for (const Order& order : orders_)
            if (!order.market) prices.insert(order.price);
        // With market orders alone, the last price is the only one that we know.
        if (prices.empty()) prices.insert(reference_);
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

    std::vector<Fill> open() {
        const Result result = indicate();
        if (result.volume == 0) return {};
        if (limit_ && std::abs(result.price - reference_) * 100LL > static_cast<long long>(*limit_) * reference_) return {};
        std::vector<Fill> fills = trade(Side::Buy, result);
        const std::vector<Fill> sells = trade(Side::Sell, result);
        fills.insert(fills.end(), sells.begin(), sells.end());
        reference_ = result.price;
        return fills;
    }

    void set_limit(int percent) { limit_ = percent; }

private:
    struct Order {
        int id;
        Side side;
        int price;
        int quantity;
        bool market;
    };

    static bool accepts(const Order& order, int price) {
        if (order.market) return true;
        return order.side == Side::Buy ? order.price >= price : order.price <= price;
    }

    bool insert(const Order& order) {
        if (places_.contains(order.id)) return false;
        orders_.push_back(order);
        places_[order.id] = std::prev(orders_.end());
        return true;
    }

    std::vector<Fill> trade(Side side, const Result& result) {
        std::vector<Order*> chosen;
        for (Order& order : orders_)
            if (order.side == side && accepts(order, result.price)) chosen.push_back(&order);
        // stable: with the same price, the older order stays first.
        std::stable_sort(chosen.begin(), chosen.end(), [side](const Order* a, const Order* b) {
            if (a->market != b->market) return a->market;
            if (a->market) return false;
            return side == Side::Buy ? a->price > b->price : a->price < b->price;
        });
        std::vector<Fill> fills;
        int left = result.volume;
        for (Order* order : chosen) {
            const int size = std::min(left, order->quantity);
            if (size == 0) break;
            left -= size;
            fills.push_back({order->id, size});
            order->quantity -= size;
            if (order->quantity == 0) cancel(fills.back().id);
        }
        return fills;
    }

    int reference_;
    std::optional<int> limit_;
    std::list<Order> orders_;  // the oldest first
    std::unordered_map<int, std::list<Order>::iterator> places_;
};
