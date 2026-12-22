# The story

The robot does not only want to know how far it is. It wants to know where to go.

# What to build

- `std::optional<std::string> route(const std::vector<std::string>& map)` returns the shortest way as a text with one letter for every step: `U` for up, `D` for down, `L` for left and `R` for right. If there is no way, the result is `nullopt`.
- `shortest_route(map)` still returns the number of steps, or -1.

The map and the rules for the robot are the same as in stage 1.

# The rules

- If there are several shortest ways, return the one that comes first in alphabetical order. `D` comes before `L`, `L` before `R`, and `R` before `U`.
- The way includes the steps to the button, if they are necessary.
- A map with 1,000 rows and 1,000 columns still takes about a second. So do not store a complete text for every cell.
- The search should exist only once in your code. `shortest_route` can use `route`, or both use the same function.

# Example

```
S.
.E       route -> "DR"

1.E
#S#
#a#      route -> "DUUR"

S#E      route -> nullopt
```

In the first map, both `DR` and `RD` have two steps, and `DR` comes first in the alphabet.

# What I will ask

- How much memory do you need for every cell?
- Why does your code find the first way in the alphabet, and not just any shortest way?
