Passengers press floor buttons inside the car. Nobody should wait forever, so the car keeps going in one direction as long as there are stops ahead, and only then turns around.

# What I need

- `select(floor)` remembers a stop. It returns `false` if the floor does not exist. Pressing a button twice changes nothing.
- `step()` does exactly one thing and reports it.

# What step() does

- No stops left: the direction becomes `None` and the result is `Idle`.
- The current floor is a stop: `Open`. The stop is done and the direction stays the same.
- Otherwise the car moves one floor and the result is `Move` with the new floor.
- A car without a direction goes towards the nearest stop. If two are equally near, it goes up.
- A moving car turns around only when there is no stop ahead of it.

# Example

```
Elevator e(10, 5);
e.select(7); e.select(4); e.select(6);
steps: Move 6, Open 6, Move 7, Open 7, Move 6, Move 5, Move 4, Open 4, Idle 4
```

Floors 4 and 6 are equally near, so the car goes up first.
