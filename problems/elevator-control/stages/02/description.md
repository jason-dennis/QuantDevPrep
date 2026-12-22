Now there are also buttons in the hallway. On every floor, people outside the car press "up" or "down" to say where they want to go. Somebody who wants to go down does not want to enter a car that is going up.

# What to build

Add one method to `Elevator`:

```
bool call(int floor, Direction direction)
```

- `floor` is where the person is waiting, and `direction` is where they want to go: `Up` or `Down`.
- It returns `true` if the call is valid. The car remembers it until it has been served. The same call again changes nothing.
- It returns `false` and changes nothing if the floor does not exist, if the direction is `None`, for `Down` on the lowest floor, and for `Up` on the highest floor.

# What is a stop now?

A floor is a stop if it was selected inside the car, or if somebody called there in any direction. One floor can have up to three requests: a selection, a call up and a call down. They are finished separately.

"Ahead" means the same as in stage 1, and it counts all stops, whatever the direction of a call.

# What step() does now

Go through these rules from top to bottom. The first one that fits decides.

If there are no stops, nothing is new: the direction becomes `None`, and the result is `Idle`.

If the car has no direction:

- The current floor is a stop: `Open`. All requests of this floor are finished. The direction stays `None`.
- Otherwise the car chooses a direction as in stage 1 and moves one floor: `Move`.

If the car has a direction:

- The current floor was selected, or somebody here called for the direction of the car: `Open`. This finishes the selection and the call for this direction. A call for the other direction stays, unless there is no stop ahead. Then the car will turn here anyway, so that call is finished too. The direction does not change in this step.
- Otherwise, if there is a stop ahead: `Move` one floor. The car passes a floor where somebody only wants the other direction.
- Otherwise the car turns around. If somebody here called for the new direction, it opens for them in the same step: `Open`, and this call is finished. If not, it moves one floor in the new direction: `Move`.

# Example 1: turning at the top

```
// starts at floor 0
Elevator e(10);
e.call(5, Direction::Down);
e.call(3, Direction::Up);

Move 1, Move 2, Move 3
// wants to go up, like the car
Open 3
Move 4, Move 5
// nothing is above, so the car turns here
Open 5
Idle 5
```

# Example 2: passing somebody

```
Elevator e(10, 4);
e.select(8);
e.step()  -> Move 5
e.call(6, Direction::Down);

// passes floor 6: 8 is still ahead
Move 6, Move 7, Move 8
Open 8
Move 7, Move 6
// now the car is going down
Open 6
Idle 6
```
