# The story

If we draw single days, we lose something: after a bad day, another bad day often follows. Such series are much more uncertain than they look, because 250 days that belong together tell us less than 250 independent ones. So we do not draw single days, but blocks of neighboring days.

# What changes

`interval` gets one more parameter at the end: `block=1`, the length of a block in days.

A new year with n days is made like this:

- Draw a random first day. All n days have the same probability. Take this day and the following ones, `block` days together. After the last day of the year comes the first one again.
- Repeat this until there are at least n days, and then cut off what is too much at the end.

# The rules

- With `block=1`, it is the same method as in stage 1.
- If `block` is smaller than 1 or larger than n, it raises `ValueError`.
- Everything else is as in stage 1.

# Example

```
values = [0, 1, 2, 3, 4], block = 2
random first days: 3, 4, 0
    -> 3 4   4 0   0 1
    -> 3 4 4 0 0          // cut off after 5 days
```

For a series in which each day is 0.8 times the day before plus something random, the range with `block=25` is more than twice as wide as with `block=1`.

# What I will ask

- What goes wrong if the block is too short, and what if it is too long?
- Why does the year have to be a circle? Which days would otherwise be drawn less often?
