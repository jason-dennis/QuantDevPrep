#pragma once

enum class Direction { None, Up, Down };
enum class Action { Idle, Move, Open };

struct Event {
    Action action;
    int floor;  // where the car is after this step
};

class Elevator {
public:
    // Floors are 0 to floors - 1.
    explicit Elevator(int floors, int start = 0) {
        (void)floors;
        (void)start;
    }

    bool select(int floor) {
        (void)floor;
        return false;
    }

    Event step() { return {Action::Idle, 0}; }

    int floor() const { return 0; }
    Direction direction() const { return Direction::None; }
};
