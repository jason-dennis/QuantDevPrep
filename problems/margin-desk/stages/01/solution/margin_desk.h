#pragma once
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
        accounts_[account].cash = cash;
        changed_.insert(account);
    }

    void set_position(const std::string& account, const std::string& symbol, std::int64_t quantity) {
        Account& a = accounts_[account];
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

    // Only accounts with a change can have a new status.
    std::vector<std::string> evaluate() {
        for (const auto& [name, price] : new_prices_) {
            Symbol& symbol = symbols_[name];
            if (symbol.price == price) continue;
            symbol.price = price;
            changed_.insert(symbol.holders.begin(), symbol.holders.end());
        }
        new_prices_.clear();
        std::vector<std::string> result;
        for (const std::string& name : changed_) {
            Account& a = accounts_[name];
            a.status = status_of(a);
            if (a.status == a.reported) continue;
            a.reported = a.status;
            result.push_back(name + "=" + text(a.status));
        }
        changed_.clear();
        return result;
    }

private:
    enum class Status { Ok, Warning, Critical };

    struct Account {
        std::int64_t cash = 0;
        std::map<std::string, std::int64_t> positions;
        Status status = Status::Ok;
        Status reported = Status::Ok;
    };

    struct Symbol {
        std::int64_t price = 0;
        std::set<std::string> holders;
    };

    static std::string text(Status s) {
        return s == Status::Ok ? "ok" : s == Status::Warning ? "warning" : "critical";
    }

    Status status_of(const Account& a) const {
        std::int64_t value = 0;
        for (const auto& [symbol, quantity] : a.positions) value += quantity * symbols_.at(symbol).price;
        const std::int64_t equity = a.cash + value;
        if (equity * 100 < value * 20) return Status::Critical;
        if (equity * 100 < value * 30) return Status::Warning;
        return Status::Ok;
    }

    std::unordered_map<std::string, Account> accounts_;
    std::unordered_map<std::string, Symbol> symbols_;
    std::map<std::string, std::int64_t> new_prices_;
    std::set<std::string> changed_;  // accounts that evaluate has to look at
};
