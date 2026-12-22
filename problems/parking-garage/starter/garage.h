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
    std::uint64_t id;  // 1, 2, 3, ... never used again
    int level;      // 0 is the first level
    SpotSize size;  // of the spot, not of the vehicle
    int number;     // 0, 1, 2, ... within this level and size
};

class Garage {
public:
    // One plan per level. The first one is level 0.
    explicit Garage(const std::vector<LevelPlan>& levels) {
        (void)levels;
    }

    // plate: identifies the vehicle.
    // Returns nullopt if nothing fits or if this plate is already inside.
    std::optional<Ticket> park(const std::string& plate, Vehicle vehicle) {
        (void)plate;
        (void)vehicle;
        return std::nullopt;
    }

    // Frees the spot. Returns false if the ticket is unknown or already used.
    bool leave(std::uint64_t ticket_id) {
        (void)ticket_id;
        return false;
    }

    // Free spots of exactly this size, over all levels.
    int free_spots(SpotSize size) const {
        (void)size;
        return 0;
    }
};
