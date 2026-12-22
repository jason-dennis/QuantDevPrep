Write the class `Elevator`: one car that moves between floors. For now, the only buttons are the ones inside the car. A passenger presses the button of the floor they want to go to, and the car has to stop there.

The car does not move on its own. Every call of `step()` lets it do exactly one thing: move by one floor, open the doors, or do nothing.

# What to build

- `Elevator(floors, start)` creates a car. `floors` is the number of floors in the building, and they are numbered from 0 to `floors - 1`. `start` is the floor where the car stands at the beginning. If it is left out, the car starts at floor 0. Both values are always valid.
- `select(floor)` is a button press inside the car. From now on, this floor is a stop. It returns `true`, or `false` if the floor does not exist. Pressing the same button again changes nothing and also returns `true`.
- `step()` does one thing and returns an `Event`: the action, and the floor where the car is after it.
- `floor()` is the floor where the car is now.
- `direction()` is the direction the car is travelling in: `Up`, `Down`, or `None` if it has no direction. A new car has the direction `None`.

# Words used here

- A stop is a selected floor where the doors have not opened yet.
- A stop is ahead if it lies in the car's direction: above the car if it goes up, below the car if it goes down.

# What step() does

Go through these rules from top to bottom. The first one that fits decides:

- There are no stops: the direction becomes `None`. Return `Idle` with the current floor.
- The current floor is a stop: open the doors. This stop is done, and the direction stays as it is. Return `Open` with the current floor.
- The car has no direction: it chooses the direction of the nearest stop, or `Up` if the nearest stops above and below are equally far. It moves one floor in the same step. Return `Move` with the new floor.
- There is a stop ahead: move one floor in the same direction. Return `Move` with the new floor.
- There are only stops behind: turn around and move one floor in the same step. Return `Move` with the new floor.

So the car never turns around while there is still a stop ahead. This way, nobody waits forever.

# Example

```
// floors 0 to 9, the car starts at floor 5
Elevator e(10, 5);
e.select(7);
e.select(4);
e.select(6);

// 4 and 6 are equally near, so it goes up
e.step()  -> Move 6
e.step()  -> Open 6
e.step()  -> Move 7
e.step()  -> Open 7
// nothing above any more, so it turns around
e.step()  -> Move 6
e.step()  -> Move 5
e.step()  -> Move 4
e.step()  -> Open 4
// the direction is None again
e.step()  -> Idle 4
```
