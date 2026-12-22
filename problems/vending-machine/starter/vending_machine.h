#pragma once
#include <string>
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
        (void)slot;
        (void)product;
        (void)price;
        (void)count;
    }

    bool insert(int coin) {
        (void)coin;
        return false;
    }

    int balance() const { return 0; }

    Sale select(const std::string& slot) {
        (void)slot;
        return {Status::UnknownSlot, "", {}};
    }

    std::vector<int> cancel() { return {}; }
};
