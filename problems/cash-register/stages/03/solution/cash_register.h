#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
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

class Offer {
public:
    virtual ~Offer() = default;
    virtual std::string name() const = 0;
    virtual long discount(const std::vector<Line>& lines) const = 0;
};

// Take three, pay two: MultiBuy(..., 3, 2)
class MultiBuy : public Offer {
public:
    MultiBuy(std::string name, std::string code, int take, int pay)
        : name_(std::move(name)), code_(std::move(code)), take_(take), pay_(pay) {
        if (take <= 0 || pay < 0 || pay > take) throw std::invalid_argument("MultiBuy");
    }

    std::string name() const override { return name_; }

    long discount(const std::vector<Line>& lines) const override {
        for (const Line& line : lines)
            if (line.code == code_) return line.quantity / take_ * (take_ - pay_) * line.price;
        return 0;
    }

private:
    std::string name_;
    std::string code_;
    int take_;
    int pay_;
};

class PercentOff : public Offer {
public:
    PercentOff(std::string name, int percent, long minimum)
        : name_(std::move(name)), percent_(percent), minimum_(minimum) {
        if (percent < 0 || percent > 100) throw std::invalid_argument("PercentOff");
    }

    std::string name() const override { return name_; }

    long discount(const std::vector<Line>& lines) const override {
        long sum = 0;
        for (const Line& line : lines) sum += line.price * line.quantity;
        return sum >= minimum_ ? sum * percent_ / 100 : 0;
    }

private:
    std::string name_;
    int percent_;
    long minimum_;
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
        for (const Discount& d : discounts()) sum -= d.amount;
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

    void add_offer(std::unique_ptr<Offer> offer) { offers_.push_back(std::move(offer)); }

private:
    std::vector<Line>::iterator find(const std::string& code) {
        return std::find_if(lines_.begin(), lines_.end(), [&](const Line& l) { return l.code == code; });
    }

    struct Discount {
        std::string name;
        long amount;
    };

    std::vector<Discount> discounts() const {
        long left = 0;
        for (const Line& line : lines_) left += line.price * line.quantity;
        std::vector<Discount> result;
        for (const auto& offer : offers_) {
            const long amount = std::min(offer->discount(lines_), left);
            if (amount <= 0) continue;
            result.push_back({offer->name(), amount});
            left -= amount;
        }
        return result;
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
        for (const Discount& d : discounts()) out += row(d.name, -d.amount);
        out += std::string(kWidth, '-') + "\n";
        out += row("TOTAL", due);
        out += row("CASH", cash);
        out += row("CHANGE", cash - due);
        return out;
    }

    const std::map<std::string, Product> products_;
    std::vector<Line> lines_;  // in the order of the first scan
    std::string receipt_;
    std::vector<std::unique_ptr<Offer>> offers_;
};
