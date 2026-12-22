#pragma once
#include <map>
#include <optional>
#include <string>

struct Product {
    // Printed on the receipt
    std::string name;
    // Of one piece, in cents
    long price;
};

class CashRegister {
public:
    // The key is the code on the product.
    explicit CashRegister(std::map<std::string, Product> products) { (void)products; }

    // Adds one piece of a product to the sale.
    bool scan(const std::string& code) {
        (void)code;
        return false;
    }

    // Removes one piece of a product from the sale.
    bool take_back(const std::string& code) {
        (void)code;
        return false;
    }

    // What the customer has to pay, in cents
    long total() const { return 0; }

    // cash: the money from the customer, in cents. Returns the change.
    std::optional<long> pay(long cash) {
        (void)cash;
        return std::nullopt;
    }
};
