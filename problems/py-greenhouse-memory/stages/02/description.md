# The story

The gardeners do not know all names by heart. They want to see what is stored in a room, and which rooms have the most settings.

# What to build

Add two methods:

- `show(room, prefix="")` returns a list with all settings of the room whose key begins with `prefix`. Each one is a text `key=value`. They are sorted by the key in the normal order of Python texts. If the room does not exist, or if nothing fits, the list is empty.
- `largest_rooms(count)` returns a list with the names of up to `count` rooms. The room with the most settings comes first. If several rooms have the same number, they are in alphabetical order. Rooms without any setting are not in the list. `count` is at least 0.

# The rules

- A key or a value can contain `=`. That changes nothing.
- The sorting uses only the key, not the complete text.

# Example

```
tomatoes: temperature 24, tempo slow, light 80
roses:    light 60
beans:    water 3

g.show("tomatoes", "temp")
    -> ["temperature=24", "tempo=slow"]
g.show("tomatoes")
    -> ["light=80", "temperature=24", "tempo=slow"]
g.largest_rooms(2)
    -> ["tomatoes", "beans"]
```

# What I will ask

A room has a million settings, and `show` is called very often with a prefix. What would you change?
