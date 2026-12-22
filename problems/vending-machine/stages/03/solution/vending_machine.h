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

enum class Status {
    Sold,
    UnknownSlot,
    SoldOut,
    NotEnoughMoney,
    ExactChangeOnly,
    OutOfService,
};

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
        if (in_service_) return false;
        if (std::find(kCoins.begin(), kCoins.end(), coin) == kCoins.end()) return false;
        inserted_.push_back(coin);
        return true;
    }

    int balance() const { return std::accumulate(inserted_.begin(), inserted_.end(), 0); }

    Sale select(const std::string& slot) {
        if (in_service_) return failed(Status::OutOfService);
        const auto it = slots_.find(slot);
        if (it == slots_.end()) return failed(Status::UnknownSlot);
        Slot& s = it->second;
        if (s.count == 0) return failed(Status::SoldOut);
        if (balance() < s.price) return failed(Status::NotEnoughMoney);
        // The inserted coins can be used for the change too.
        std::map<int, int> available = coins_;
        for (const int coin : inserted_) ++available[coin];
        std::optional<std::vector<int>> change = fewest_coins(available, balance() - s.price);
        if (!change) return failed(Status::ExactChangeOnly);
        for (const int coin : *change) --available[coin];
        coins_ = std::move(available);
        --s.count;
        inserted_.clear();
        return {Status::Sold, s.product, std::move(*change)};
    }

    std::vector<int> cancel() { return std::exchange(inserted_, {}); }

    void add_coins(int coin, int count) {
        if (std::find(kCoins.begin(), kCoins.end(), coin) == kCoins.end() || count < 0)
            throw std::invalid_argument("VendingMachine::add_coins");
        coins_[coin] += count;
    }

    int coin_count(int coin) const {
        const auto it = coins_.find(coin);
        return it == coins_.end() ? 0 : it->second;
    }

    bool start_service() {
        if (in_service_ || !inserted_.empty()) return false;
        in_service_ = true;
        return true;
    }

    bool end_service() { return std::exchange(in_service_, false); }

    int collect(int keep) {
        if (!in_service_) throw std::logic_error("VendingMachine::collect outside service");
        int total = 0;
        for (auto& [coin, count] : coins_) {
            const int taken = std::max(0, count - keep);
            count -= taken;
            total += taken * coin;
        }
        return total;
    }

private:
    struct Slot {
        std::string product;
        int price;
        int count;
    };
    static constexpr std::array<int, 6> kCoins{200, 100, 50, 20, 10, 5};

    static Sale failed(Status status) { return {status, "", {}}; }

    // Always taking the largest coin fails with limited coins: 60 from one 50
    // and three 20s. So this looks at every amount up to the wanted one.
    static std::optional<std::vector<int>> fewest_coins(const std::map<int, int>& available,
                                                        int amount) {
        const auto size = static_cast<std::size_t>(amount / 5 + 1);
        constexpr int kImpossible = 1'000'000;
        std::vector<int> best(size, kImpossible);  // fewest coins per amount
        best[0] = 0;
        std::vector<std::vector<int>> used;        // per coin type: how many, per amount
        for (const int coin : kCoins) {
            const auto step = static_cast<std::size_t>(coin / 5);
            const auto it = available.find(coin);
            const int count = it == available.end() ? 0 : it->second;
            std::vector<int> next = best;
            std::vector<int> taken(size, 0);
            for (std::size_t a = 0; a < size; ++a) {
                for (int n = 1; n <= count && static_cast<std::size_t>(n) * step <= a; ++n) {
                    const int total = best[a - static_cast<std::size_t>(n) * step] + n;
                    if (total < next[a]) {
                        next[a] = total;
                        taken[a] = n;
                    }
                }
            }
            best = std::move(next);
            used.push_back(std::move(taken));
        }
        if (best[size - 1] >= kImpossible) return std::nullopt;
        std::vector<int> coins;
        std::size_t rest = size - 1;
        for (std::size_t i = kCoins.size(); i-- > 0;) {
            const int n = used[i][rest];
            coins.insert(coins.end(), static_cast<std::size_t>(n), kCoins[i]);
            rest -= static_cast<std::size_t>(n) * static_cast<std::size_t>(kCoins[i] / 5);
        }
        return coins;
    }

    std::map<std::string, Slot> slots_;
    std::vector<int> inserted_;
    std::map<int, int> coins_;  // owned by the machine
    bool in_service_ = false;
};
