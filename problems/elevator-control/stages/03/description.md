The building gets several cars that share the hallway buttons. When somebody calls, you choose one car, and that car keeps the call.

# What I need

```
class Building {
    Building(int cars, int floors);             // all cars start at floor 0
    int call(int floor, Direction direction);   // index of the chosen car, or -1 if invalid
    bool select(int car, int floor);
    std::vector<Event> step();                  // one step of every car, by index
    const Elevator& car(int index) const;
};
```

# Which car

Take the car that has to travel the fewest floors. If several are equal, take the lowest index. The distance of a car is:

- No direction: the difference between the floors.
- The caller is ahead of the car, or at its floor, and wants the same direction: the difference between the floors.
- Everything else: the car first goes to its turning point and then to the caller. The turning point is the farthest stop in its current direction. If the caller is ahead but wants the other direction, the turning point is at least the floor of the caller. A car without a stop ahead turns where it is.

Door times and later stops do not count. It is an estimate, and I know that.
