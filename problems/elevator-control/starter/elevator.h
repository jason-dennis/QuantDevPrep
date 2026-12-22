#pragma once

enum class Direction { None, Up, Down };
// What the car did in one step: nothing, moved by one floor, or opened its doors.
enum class Action { Idle, Move, Open };

struct Event {
    Action action;
    int floor;  // where the car is after this step
};

class Elevator {
public:
    // floors: how many floors the building has. They are numbered 0 to floors - 1.
    // start:  the floor where the car stands at the beginning.
    explicit Elevator(int floors, int start = 0) {
        (void)floors;
        (void)start;
    }

    // Somebody inside the car presses the button of this floor.
    // Returns false if the floor does not exist.
    bool select(int floor) {
        (void)floor;
        return false;
    }

    // Does one thing: moves one floor, opens the doors, or nothing.
    Event step() { return {Action::Idle, 0}; }

    // Where the car is now.
    int floor() const { return 0; }
    // Where the car is going. None if it has no direction.
    Direction direction() const { return Direction::None; }
};
