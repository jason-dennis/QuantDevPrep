#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <set>
#include <vector>

enum class Direction { None, Up, Down };
enum class Action { Idle, Move, Open };

struct Event {
    Action action;
    int floor;  // where the car is after this step
};

class Elevator {
public:
    // Floors are 0 to floors - 1.
    explicit Elevator(int floors, int start = 0) : floors_(floors), floor_(start) {}

    bool select(int floor) {
        if (floor < 0 || floor >= floors_) return false;
        inside_.insert(floor);
        return true;
    }

    Event step() {
        if (nothing_to_do()) {
            direction_ = Direction::None;
            return {Action::Idle, floor_};
        }
        if (direction_ == Direction::None) {
            if (wanted(floor_)) return open_for_everyone();
            direction_ = towards_nearest();
        }
        if (wanted(floor_)) return open_for_everyone();
        if (!stops_ahead()) direction_ = opposite(direction_);
        floor_ += direction_ == Direction::Up ? 1 : -1;
        return {Action::Move, floor_};
    }

    int floor() const { return floor_; }
    Direction direction() const { return direction_; }

private:
    static Direction opposite(Direction d) {
        return d == Direction::Up ? Direction::Down : Direction::Up;
    }
    bool nothing_to_do() const { return inside_.empty(); }
    bool wanted(int floor) const { return inside_.contains(floor); }

    Event open_for_everyone() {
        inside_.erase(floor_);
        return {Action::Open, floor_};
    }

    bool stops_ahead() const {
        return direction_ == Direction::Up ? *inside_.rbegin() > floor_ : *inside_.begin() < floor_;
    }

    Direction towards_nearest() const {
        const auto above = inside_.upper_bound(floor_);
        if (above == inside_.end()) return Direction::Down;
        if (above == inside_.begin()) return Direction::Up;
        return *above - floor_ <= floor_ - *std::prev(above) ? Direction::Up : Direction::Down;
    }

    int floors_;
    int floor_;
    Direction direction_ = Direction::None;
    std::set<int> inside_;  // buttons pressed in the car
};
