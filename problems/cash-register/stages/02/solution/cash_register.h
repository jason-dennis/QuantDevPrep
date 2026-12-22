#pragma once
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct Product {
    std::string name;
    long price;
};

struct Line {
    std::string code;
    std::string name;
    long price;  // for one piece
    int quantity;
};

class CashRegister {
public:
    // The key is the code on the product.
    explicit CashRegister(std::map<std::string, Product> products) : products_(std::move(products)) {}

    bool scan(const std::string& code) {
        const auto product = products_.find(code);
        if (product == products_.end()) return false;
        const auto line = find(code);
        if (line != lines_.end())
            ++line->quantity;
        else
            lines_.push_back({code, product->second.name, product->second.price, 1});
        return true;
    }

    bool take_back(const std::string& code) {
        const auto line = find(code);
        if (line == lines_.end()) return false;
        if (--line->quantity == 0) lines_.erase(line);
        return true;
    }

    long total() const {
        long sum = 0;
        for (const Line& line : lines_) sum += line.price * line.quantity;
        return sum;
    }

    std::optional<long> pay(long cash) {
        const long due = total();
        if (lines_.empty() || cash < due) return std::nullopt;
        receipt_ = print(due, cash);
        lines_.clear();
        return cash - due;
    }

    // Of the last sale that was paid
    const std::string& receipt() const { return receipt_; }

private:
    std::vector<Line>::iterator find(const std::string& code) {
        return std::find_if(lines_.begin(), lines_.end(), [&](const Line& l) { return l.code == code; });
    }

    static constexpr std::size_t kWidth = 30;

    static std::string money(long cents) {
        const std::string sign = cents < 0 ? "-" : "";
        cents = std::abs(cents);
        const std::string rest = std::to_string(cents % 100);
        return sign + std::to_string(cents / 100) + (rest.size() == 1 ? ".0" : ".") + rest;
    }

    static std::string row(std::string text, long cents) {
        const std::string amount = money(cents);
        text.resize(std::min(text.size(), kWidth - amount.size() - 1));
        return text + std::string(kWidth - text.size() - amount.size(), ' ') + amount + "\n";
    }

    std::string print(long due, long cash) const {
        std::string out;
        for (const Line& l : lines_)
            out += row(l.quantity == 1 ? l.name : std::to_string(l.quantity) + " x " + l.name, l.price * l.quantity);
        out += std::string(kWidth, '-') + "\n";
        out += row("TOTAL", due);
        out += row("CASH", cash);
        out += row("CHANGE", cash - due);
        return out;
    }

    const std::map<std::string, Product> products_;
    std::vector<Line> lines_;  // in the order of the first scan
    std::string receipt_;
};
