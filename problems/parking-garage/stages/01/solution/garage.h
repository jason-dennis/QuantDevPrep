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

class Garage {
public:
    explicit Garage(const std::vector<LevelPlan>& levels) {
        for (std::size_t level = 0; level < levels.size(); ++level) {
            add_spots(SpotSize::Small, static_cast<int>(level), levels[level].small);
            add_spots(SpotSize::Medium, static_cast<int>(level), levels[level].medium);
            add_spots(SpotSize::Large, static_cast<int>(level), levels[level].large);
        }
    }

    std::optional<Ticket> park(const std::string& plate, Vehicle vehicle) {
        if (plates_.contains(plate)) return std::nullopt;
        // A vehicle fits its own size and every larger one.
        for (std::size_t size = static_cast<std::size_t>(vehicle); size < free_.size(); ++size) {
            if (free_[size].empty()) continue;
            const auto [level, number] = *free_[size].begin();
            free_[size].erase(free_[size].begin());
            const Ticket ticket{next_id_++, level, static_cast<SpotSize>(size), number};
            parked_.emplace(ticket.id, Parked{ticket, plate});
            plates_.insert(plate);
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
        return true;
    }

    int free_spots(SpotSize size) const {
        return static_cast<int>(free_[static_cast<std::size_t>(size)].size());
    }

private:
    struct Parked {
        Ticket ticket;
        std::string plate;
    };

    void add_spots(SpotSize size, int level, int count) {
        for (int i = 0; i < count; ++i) free_[static_cast<std::size_t>(size)].emplace(level, i);
    }

    // Free spots per size, ordered by level and then number.
    std::array<std::set<std::pair<int, int>>, 3> free_;
    std::unordered_map<std::uint64_t, Parked> parked_;
    std::unordered_set<std::string> plates_;
    std::uint64_t next_id_ = 1;
};
