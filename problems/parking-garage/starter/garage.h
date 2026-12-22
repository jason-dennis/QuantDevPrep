#pragma once
#include <cstdint>
#include <optional>
#include <string>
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
        (void)levels;
    }

    std::optional<Ticket> park(const std::string& plate, Vehicle vehicle) {
        (void)plate;
        (void)vehicle;
        return std::nullopt;
    }

    bool leave(std::uint64_t ticket_id) {
        (void)ticket_id;
        return false;
    }

    int free_spots(SpotSize size) const {
        (void)size;
        return 0;
    }
};
