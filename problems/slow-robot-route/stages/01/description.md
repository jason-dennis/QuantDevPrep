# The story

At night, a robot drives through a warehouse from its start to the exit. An alarm system uses a laser, and the robot must not go into its light. Somewhere there is a button that switches the laser off. Sometimes it is shorter to go to the button first, and sometimes there is no other way.

An intern wrote `shortest_route`. The result is always right. For the small test map, it was fine. For the real warehouse, it did not finish over the weekend.

# The map

The map is a list of texts. Each text is one row, and all rows have the same length. Every character is one cell:

```
.   free floor
#   a shelf
S   the start of the robot
E   the exit
1   the laser
a   the button for the laser
```

There is at most one of each `S`, `E`, `1` and `a`.

# How the robot moves

- In one step, it goes to the next cell up, down, left or right. It cannot leave the map.
- It cannot enter a shelf or the cell of the laser.
- The laser shines up, down, left and right at the same time. Its light goes over all cells up to the next shelf or the edge of the map. Only shelves stop it.
- The robot must not enter a cell with light. This also counts for the button: if it is in the light, the robot cannot reach it.
- As soon as the robot is on the button, the laser is off for the rest of the night. Then all cells that had light are allowed. The laser itself is still in the way.
- The exit is always allowed, also if it is in the light. As soon as the robot is there, it is done.
- The start is never in the light.
- The robot can visit the same cell more than once.

# What to do

- `shortest_route(map)` returns the smallest number of steps from `S` to `E`. It returns -1 if there is no way, or if the map has no `S` or no `E`. This is exactly what the old code does.
- Rewrite everything in the file so that a map with 1,000 rows and 1,000 columns takes about a second or less.
- The other functions in the file are not used by the tests. You can remove them.

The small tests already pass with the old code. The big ones do not, because they are stopped after 10 seconds.

# Example

```
1.E
#S#
#a#
```

The result is 4. The laser shines to the right over the whole first row. So the robot first goes down to the button, then up twice, and then right to the exit. Without the button, the result is -1, because the cell above the start is in the light.

# What I look at

The tests only check the results and the time. In an interview, I also read the code: can I see the rules of the warehouse in it, or only loops and numbers?

# What I will ask

- How many ways does the old code try? Why does it get so slow so suddenly?
- Why is it not enough to remember which cells you have already seen?
