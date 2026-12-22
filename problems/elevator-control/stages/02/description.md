On every floor people press "up" or "down". Somebody who wants to go down does not want a car that is going up.

# What I need

```
bool call(int floor, Direction direction)
```

It returns `false` if the floor does not exist, for `Direction::None`, for "down" on the lowest floor and for "up" on the highest floor.

# What changes in step()

Selected floors and calls are all stops, and the rules of stage 1 still hold, with these additions:

- A moving car opens at the current floor if that floor was selected inside, or if somebody there called for the direction the car is moving in. That finishes the selection and the call for this direction. A call for the other direction stays.
- If there is no stop ahead, this floor is the turning point. When the car opens for one of the reasons above, both calls at this floor are finished.
- If there is no stop ahead and only somebody for the other direction is waiting here, the car changes its direction and opens for them in the same step.
- A car without a direction that has any stop at its floor opens and finishes everything there.

# Example

```
Elevator e(10);
e.call(5, Direction::Down); e.call(3, Direction::Up);
steps: 1, 2, 3, Open 3, 4, 5, Open 5
```

At floor 5 the car turns around, because nothing is above.
