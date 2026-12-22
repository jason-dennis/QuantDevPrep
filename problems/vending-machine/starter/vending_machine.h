#pragma once
#include <string>
#include <vector>

enum class Status { Sold, UnknownSlot, SoldOut, NotEnoughMoney };

struct Sale {
    Status status;
    std::string product;      // empty unless sold
    std::vector<int> change;  // coins, empty unless sold
};

// All amounts are in cents.
class VendingMachine {
public:
    // slot:    the name of the slot, for example "A1"
    // product: what the slot contains
    // price:   the price of one piece
    // count:   how many pieces there are
    void load(const std::string& slot, const std::string& product, int price, int count) {
        (void)slot;
        (void)product;
        (void)price;
        (void)count;
    }

    // Returns false if the machine does not know this coin.
    bool insert(int coin) {
        (void)coin;
        return false;
    }

    // The value of the coins inserted since the last sale or cancel.
    int balance() const { return 0; }

    // Tries to sell one piece from this slot.
    Sale select(const std::string& slot) {
        (void)slot;
        return {Status::UnknownSlot, "", {}};
    }

    // Gives back the inserted coins, in the order in which they were inserted.
    std::vector<int> cancel() { return {}; }
};
