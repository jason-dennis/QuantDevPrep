# The story

The new warehouse is better protected. It has up to eight lasers, and each of them has its own button.

# What changes in the map

- The lasers are `1` to `8`, and the buttons are `a` to `h`. Button `a` switches off laser `1`, button `b` switches off laser `2`, and so on.
- Each laser and each button appears at most once. There can be a laser without a button. It is never off. There can also be a button without a laser. It has no effect.

# What to build

`route(map)` and `shortest_route(map)` stay as they are, but they understand the new maps.

# The rules

- All rules from the stages 1 and 2 still count.
- A cell can be in the light of several lasers. The robot can only enter it if all of these lasers are off.
- The light of one laser goes over the other lasers and over buttons. Only shelves stop it.
- The start is not in the light of any laser. The exit is always allowed.
- The maps have up to 100 rows and 100 columns.

# Example

```
b.S.a
##.##
1...#
##.##
2...#
##E##
```

The way to the exit goes down through the light of both lasers, so the robot needs both buttons. It can take `b` or `a` first, and both ways have 13 steps. The first one in the alphabet is `LLRRRRLLDDDDD`: two steps left to `b`, four steps right to `a`, two steps back, and five steps down.

# What I look at

How many places in your code did you have to change?

# What I will ask

What happens to your solution with 40 lasers?
