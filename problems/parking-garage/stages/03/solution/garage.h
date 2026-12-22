#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

enum class Vehicle { Motorcycle, Car, Truck };
enum class SpotSize { Small, Medium, Large };

// How many spots of each size one level has.
struct LevelPlan {
    int small = 0;
    int medium = 0;
    int large = 0;
};

struct Ticket {
    std::uint64_t id;
    int level;      // 0 is the entrance level
    SpotSize size;
    int number;     // 0, 1, 2, ... within this level and size
};

using Minutes = std::int64_t;
using Cents = std::int64_t;

// Knows prices and nothing about spots.
class PricingPolicy {
public:
    virtual ~PricingPolicy() = default;
    virtual Cents fee(Vehicle vehicle, Minutes stay) const = 0;
};

class HourlyPricing : public PricingPolicy {
public:
    explicit HourlyPricing(std::array<Cents, 3> per_hour) : per_hour_(per_hour) {}

    Cents fee(Vehicle vehicle, Minutes stay) const override {
        return (stay + 59) / 60 * per_hour_[static_cast<std::size_t>(vehicle)];
    }

private:
    std::array<Cents, 3> per_hour_;
};

// The other rules wrap a policy, so they combine in any order.
class GracePeriod : public PricingPolicy {
public:
    GracePeriod(std::unique_ptr<const PricingPolicy> inner, Minutes free)
        : inner_(std::move(inner)), free_(free) {}

    Cents fee(Vehicle vehicle, Minutes stay) const override {
        return stay <= free_ ? 0 : inner_->fee(vehicle, stay);
    }

private:
    std::unique_ptr<const PricingPolicy> inner_;
    Minutes free_;
};

class DailyCap : public PricingPolicy {
public:
    DailyCap(std::unique_ptr<const PricingPolicy> inner, Cents cap)
        : inner_(std::move(inner)), cap_(cap) {}

    Cents fee(Vehicle vehicle, Minutes stay) const override {
        constexpr Minutes kDay = 24 * 60;
        const Cents full_day = std::min(cap_, inner_->fee(vehicle, kDay));
        return stay / kDay * full_day + std::min(cap_, inner_->fee(vehicle, stay % kDay));
    }

private:
    std::unique_ptr<const PricingPolicy> inner_;
    Cents cap_;
};

class Garage {
public:
    explicit Garage(const std::vector<LevelPlan>& levels) {
        for (std::size_t level = 0; level < levels.size(); ++level) {
            add_spots(SpotSize::Small, static_cast<int>(level), levels[level].small);
            add_spots(SpotSize::Medium, static_cast<int>(level), levels[level].medium);
            add_spots(SpotSize::Large, static_cast<int>(level), levels[level].large);
        }
    }

    Garage(const std::vector<LevelPlan>& levels, std::unique_ptr<const PricingPolicy> pricing)
        : Garage(levels) {
        pricing_ = std::move(pricing);
    }

    std::optional<Ticket> park(const std::string& plate, Vehicle vehicle, Minutes now = 0) {
        if (plates_.contains(plate)) return std::nullopt;
        // A vehicle fits its own size and every larger one.
        for (std::size_t size = static_cast<std::size_t>(vehicle); size < free_.size(); ++size) {
            if (free_[size].empty()) continue;
            const auto [level, number] = *free_[size].begin();
            free_[size].erase(free_[size].begin());
            const Ticket ticket{next_id_++, level, static_cast<SpotSize>(size), number};
            parked_.emplace(ticket.id, Parked{ticket, plate, vehicle, now});
            plates_.insert(plate);
            if (free_[size].empty()) notify(ticket.size, false);
            return ticket;
        }
        return std::nullopt;
    }

    bool leave(std::uint64_t ticket_id) {
        const auto it = parked_.find(ticket_id);
        if (it == parked_.end()) return false;
        const Ticket ticket = it->second.ticket;
        plates_.erase(it->second.plate);
        parked_.erase(it);
        auto& spots = free_[static_cast<std::size_t>(ticket.size)];
        spots.emplace(ticket.level, ticket.number);
        if (spots.size() == 1) notify(ticket.size, true);
        return true;
    }

    std::optional<Cents> checkout(std::uint64_t ticket_id, Minutes now) {
        const auto it = parked_.find(ticket_id);
        if (it == parked_.end()) return std::nullopt;
        const Cents fee =
            pricing_ ? pricing_->fee(it->second.vehicle, now - it->second.entered) : 0;
        leave(ticket_id);
        return fee;
    }

    using Listener = std::function<void(SpotSize, bool available)>;
    void on_availability(Listener listener) { listeners_.push_back(std::move(listener)); }

    int free_spots(SpotSize size) const {
        return static_cast<int>(free_[static_cast<std::size_t>(size)].size());
    }

private:
    struct Parked {
        Ticket ticket;
        std::string plate;
        Vehicle vehicle;
        Minutes entered;
    };

    void add_spots(SpotSize size, int level, int count) {
        for (int i = 0; i < count; ++i) free_[static_cast<std::size_t>(size)].emplace(level, i);
    }
    // Called last, so a listener always sees a consistent garage.
    void notify(SpotSize size, bool available) {
        for (const Listener& listener : listeners_) listener(size, available);
    }

    // Free spots per size, ordered by level and then number.
    std::array<std::set<std::pair<int, int>>, 3> free_;
    std::unordered_map<std::uint64_t, Parked> parked_;
    std::unordered_set<std::string> plates_;
    std::uint64_t next_id_ = 1;
    std::unique_ptr<const PricingPolicy> pricing_;
    std::vector<Listener> listeners_;
};
