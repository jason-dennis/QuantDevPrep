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

    bool call(int floor, Direction direction) {
        if (floor < 0 || floor >= floors_ || direction == Direction::None) return false;
        if (floor == 0 && direction == Direction::Down) return false;
        if (floor == floors_ - 1 && direction == Direction::Up) return false;
        calls(direction).insert(floor);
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
        const bool ahead = stops_ahead();
        if (inside_.contains(floor_) || calls(direction_).contains(floor_)) {
            if (!ahead) return open_for_everyone();
            inside_.erase(floor_);
            calls(direction_).erase(floor_);
            return {Action::Open, floor_};
        }
        if (!ahead) {
            // Turning point. Somebody may wait here to go the other way.
            direction_ = opposite(direction_);
            if (calls(direction_).erase(floor_) > 0) return {Action::Open, floor_};
        }
        floor_ += direction_ == Direction::Up ? 1 : -1;
        return {Action::Move, floor_};
    }

    int floor() const { return floor_; }
    Direction direction() const { return direction_; }

    // Floors to travel until the car can pick somebody up at this floor.
    int distance_to(int floor, Direction direction) const {
        if (direction_ == Direction::None) return std::abs(floor - floor_);
        const bool ahead = direction_ == Direction::Up ? floor >= floor_ : floor <= floor_;
        if (ahead && direction == direction_) return std::abs(floor - floor_);
        int turn = ahead ? floor : floor_;
        for (const std::set<int>* stops : {&inside_, &up_, &down_}) {
            if (stops->empty()) continue;
            turn = direction_ == Direction::Up ? std::max(turn, *stops->rbegin())
                                               : std::min(turn, *stops->begin());
        }
        return std::abs(turn - floor_) + std::abs(turn - floor);
    }

private:
    static Direction opposite(Direction d) {
        return d == Direction::Up ? Direction::Down : Direction::Up;
    }
    std::set<int>& calls(Direction d) { return d == Direction::Up ? up_ : down_; }
    bool nothing_to_do() const { return inside_.empty() && up_.empty() && down_.empty(); }
    bool wanted(int floor) const {
        return inside_.contains(floor) || up_.contains(floor) || down_.contains(floor);
    }

    Event open_for_everyone() {
        inside_.erase(floor_);
        up_.erase(floor_);
        down_.erase(floor_);
        return {Action::Open, floor_};
    }

    bool stops_ahead() const {
        for (const std::set<int>* stops : {&inside_, &up_, &down_}) {
            if (stops->empty()) continue;
            if (direction_ == Direction::Up ? *stops->rbegin() > floor_ : *stops->begin() < floor_)
                return true;
        }
        return false;
    }

    Direction towards_nearest() const {
        int above = floors_ * 2;  // further away than any real stop
        int below = floors_ * 2;
        for (const std::set<int>* stops : {&inside_, &up_, &down_}) {
            const auto next = stops->upper_bound(floor_);
            if (next != stops->end()) above = std::min(above, *next - floor_);
            if (next != stops->begin()) below = std::min(below, floor_ - *std::prev(next));
        }
        return above <= below ? Direction::Up : Direction::Down;
    }

    int floors_;
    int floor_;
    Direction direction_ = Direction::None;
    std::set<int> inside_;  // buttons pressed in the car
    std::set<int> up_;      // people waiting to go up
    std::set<int> down_;    // people waiting to go down
};

class Building {
public:
    Building(int cars, int floors)
        : cars_(static_cast<std::size_t>(cars), Elevator(floors)) {}

    int call(int floor, Direction direction) {
        std::size_t best = 0;
        for (std::size_t i = 1; i < cars_.size(); ++i) {
            if (cars_[i].distance_to(floor, direction) < cars_[best].distance_to(floor, direction))
                best = i;
        }
        return cars_[best].call(floor, direction) ? static_cast<int>(best) : -1;
    }

    bool select(int car, int floor) { return cars_[static_cast<std::size_t>(car)].select(floor); }

    std::vector<Event> step() {
        std::vector<Event> events;
        for (Elevator& car : cars_) events.push_back(car.step());
        return events;
    }

    const Elevator& car(int index) const { return cars_[static_cast<std::size_t>(index)]; }

private:
    std::vector<Elevator> cars_;
};
