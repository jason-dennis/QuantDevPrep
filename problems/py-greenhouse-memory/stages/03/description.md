# The story

Some settings are only for a while: "extra light for the next two hours". After that, they should disappear by themselves. For that, the database has to know the time.

# What changes

Every method gets the current time as its first parameter. It is a whole number of minutes and never gets smaller from one call to the next. Two calls can have the same time.

- `set(time, room, key, value, lasts=None)`. `lasts` is the number of minutes for which this value is valid, at least 1. With `None`, it is valid forever.
- `get(time, room, key)`, `remove(time, room, key)`, `show(time, room, prefix="")` and `largest_rooms(time, count)` work as before.

# The rules

- A value that is stored at the time t with `lasts=5` is there at t, t + 1, ..., t + 4. At t + 5, it is gone.
- A value that is gone behaves as if it had been removed: `get` and `set` return `None`, `remove` returns `False`, and the other two methods do not see it.
- A new `set` replaces everything: the value and also how long it is valid. So `set` without `lasts` makes a setting valid forever again.

# Example

```
g.set(10, "roses", "light", "90", 5)   -> None
g.get(14, "roses", "light")            -> "90"
g.set(14, "roses", "light", "95", 5)   -> "90"
g.get(18, "roses", "light")            -> "95"
g.get(19, "roses", "light")            -> None
```

# What I will ask

- When do you really delete values that are gone from the memory?
- Why is it good for the tests that the time is a parameter?
