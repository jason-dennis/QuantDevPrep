#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

class MarginDesk {
public:
    void open_account(const std::string& account, std::int64_t cash) {
        Account& a = accounts_[account];
        a.cash = cash;
        a.status = Status::Ok;  // also if it was closed before
        changed_.insert(account);
    }

    void set_position(const std::string& account, const std::string& symbol, std::int64_t quantity) {
        Account& a = accounts_[account];
        if (a.status == Status::Closed) return;
        if (quantity == 0) {
            a.positions.erase(symbol);
            symbols_[symbol].holders.erase(account);
        } else {
            a.positions[symbol] = quantity;
            symbols_[symbol].holders.insert(account);
        }
        changed_.insert(account);
    }

    // The new price counts from the next evaluate on.
    void set_price(const std::string& symbol, std::int64_t price) { new_prices_[symbol] = price; }

    // The price falls by one cent for every `quantity` pieces that we sell at once.
    void set_depth(const std::string& symbol, std::int64_t quantity) { symbols_[symbol].depth = quantity; }

    // Only accounts with a change can have a new status.
    std::vector<std::string> evaluate() {
        for (const auto& [name, price] : new_prices_) {
            Symbol& symbol = symbols_[name];
            if (symbol.price == price) continue;
            symbol.price = price;
            changed_.insert(symbol.holders.begin(), symbol.holders.end());
        }
        new_prices_.clear();
        std::set<std::string> seen;
        while (!changed_.empty()) {
            std::vector<std::string> to_close;
            for (const std::string& name : changed_) {
                Account& a = accounts_[name];
                if (a.status == Status::Closed) continue;
                a.status = status_of(a);
                if (a.status == Status::Closed) to_close.push_back(name);
            }
            seen.merge(changed_);
            changed_.clear();
            sell_everything(to_close);
        }
        std::vector<std::string> result;
        for (const std::string& name : seen) {
            Account& a = accounts_[name];
            if (a.status == a.reported) continue;
            a.reported = a.status;
            result.push_back(name + "=" + text(a.status));
        }
        return result;
    }

    std::int64_t cash(const std::string& account) const { return accounts_.at(account).cash; }
    std::int64_t price(const std::string& symbol) const { return symbols_.at(symbol).price; }

private:
    enum class Status { Ok, Warning, Closed };

    struct Account {
        std::int64_t cash = 0;
        std::map<std::string, std::int64_t> positions;
        Status status = Status::Ok;
        Status reported = Status::Ok;
    };

    struct Symbol {
        std::int64_t price = 0;
        std::int64_t depth = 0;  // 0: our sales do not move the price
        std::set<std::string> holders;
    };

    static std::string text(Status s) {
        return s == Status::Ok ? "ok" : s == Status::Warning ? "warning" : "closed";
    }

    Status status_of(const Account& a) const {
        std::int64_t value = 0;
        for (const auto& [symbol, quantity] : a.positions) value += quantity * symbols_.at(symbol).price;
        const std::int64_t equity = a.cash + value;
        if (equity * 100 < value * 20) return Status::Closed;
        if (equity * 100 < value * 30) return Status::Warning;
        return Status::Ok;
    }

    // All at the price of this round. The prices only fall after that.
    void sell_everything(const std::vector<std::string>& names) {
        std::map<std::string, std::int64_t> sold;
        for (const std::string& name : names) {
            Account& a = accounts_[name];
            for (const auto& [symbol, quantity] : a.positions) {
                Symbol& s = symbols_[symbol];
                a.cash += quantity * s.price;
                s.holders.erase(name);
                sold[symbol] += quantity;
            }
            a.positions.clear();
        }
        for (const auto& [name, quantity] : sold) {
            Symbol& s = symbols_[name];
            if (s.depth == 0) continue;
            const std::int64_t price = std::max<std::int64_t>(std::min<std::int64_t>(s.price, 1), s.price - quantity / s.depth);
            if (price == s.price) continue;
            s.price = price;
            changed_.insert(s.holders.begin(), s.holders.end());
        }
    }

    std::unordered_map<std::string, Account> accounts_;
    std::unordered_map<std::string, Symbol> symbols_;
    std::map<std::string, std::int64_t> new_prices_;
    std::set<std::string> changed_;  // accounts that evaluate has to look at
};
