#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

enum class Status { Sold, UnknownSlot, SoldOut, NotEnoughMoney };

struct Sale {
    Status status;
    std::string product;      // empty unless sold
    std::vector<int> change;  // coins, empty unless sold
};

class VendingMachine {
public:
    void load(const std::string& slot, const std::string& product, int price, int count) {
        if (price <= 0 || price % 5 != 0 || count < 0)
            throw std::invalid_argument("VendingMachine::load");
        slots_[slot] = {product, price, count};
    }

    bool insert(int coin) {
        if (std::find(kCoins.begin(), kCoins.end(), coin) == kCoins.end()) return false;
        inserted_.push_back(coin);
        return true;
    }

    int balance() const { return std::accumulate(inserted_.begin(), inserted_.end(), 0); }

    Sale select(const std::string& slot) {
        const auto it = slots_.find(slot);
        if (it == slots_.end()) return failed(Status::UnknownSlot);
        Slot& s = it->second;
        if (s.count == 0) return failed(Status::SoldOut);
        if (balance() < s.price) return failed(Status::NotEnoughMoney);
        std::vector<int> change;
        int rest = balance() - s.price;
        for (const int coin : kCoins) {
            for (; rest >= coin; rest -= coin) change.push_back(coin);
        }
        --s.count;
        inserted_.clear();
        return {Status::Sold, s.product, std::move(change)};
    }

    std::vector<int> cancel() { return std::exchange(inserted_, {}); }

private:
    struct Slot {
        std::string product;
        int price;
        int count;
    };
    static constexpr std::array<int, 6> kCoins{200, 100, 50, 20, 10, 5};

    static Sale failed(Status status) { return {status, "", {}}; }

    std::map<std::string, Slot> slots_;
    std::vector<int> inserted_;
};
