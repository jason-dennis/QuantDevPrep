The building gets several cars. They share the hallway buttons: when somebody calls, you choose one car, and this car keeps the call until it has served it. The buttons inside a car still belong to that car only.

# What to build

Add a class `Building` to the same file. `Elevator` keeps its behaviour from stage 2.

```
class Building {
public:
    Building(int cars, int floors);
    int call(int floor, Direction direction);
    bool select(int car, int floor);
    std::vector<Event> step();
    const Elevator& car(int index) const;
};
```

- `Building(cars, floors)` creates `cars` elevators, at least one, for a building with `floors` floors. All cars start at floor 0. The first car has the index 0.
- `call(floor, direction)` is a hallway button. It chooses a car, gives it the call, and returns the index of this car. For a call that `Elevator::call` would refuse, it returns -1 and no car changes.
- `select(car, floor)` is a button inside the car with this index. It returns the same as `Elevator::select`. The index is always valid.
- `step()` lets every car do one step. The result has one event per car, in the order of the indexes.
- `car(index)` gives access to one car.

# Which car gets the call?

The car with the smallest distance, counted in floors. If several cars have the same distance, take the one with the lowest index.

The distance is the number of floors the car travels until it can pick up the caller. Use these rules, even though they are only an estimate. Time for opening doors does not count, and neither do requests that may come later.

- The car has no direction: the difference between its floor and the floor of the caller.
- The caller is ahead of the car or at its floor, and wants the direction of the car: also the difference between the two floors.
- In all other cases the car has to turn around first. The distance is the way to the turning point plus the way from there to the caller.

The turning point is the farthest floor in the direction of the car among these: the floor of the car itself, all of its stops, and the floor of the caller. For a car that is going up, this is simply the highest of these floors. For a car that is going down, it is the lowest.

# Example

A car is at floor 2, going up, and its only stop is floor 6:

```
// on the way
caller at 4, Up    -> 4 - 2 = 2
// turns at 6
caller at 4, Down  -> (6 - 2) + (6 - 4) = 6
// turns at 6
caller at 1, Up    -> (6 - 2) + (6 - 1) = 9
// turns at 8, the floor of the caller
caller at 8, Down  -> (8 - 2) + (8 - 8) = 6
```

If a second car stands at floor 0 without a direction, its distances are 4, 4, 1 and 8. So the calls go to car 0, 1, 1 and 0. Each case is a separate question here: a call that a car has accepted becomes one of its stops, and that changes the next distances.
