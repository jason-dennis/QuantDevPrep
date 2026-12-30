# The story

A night train goes through many cities. A passenger does not have to stay until the end. If somebody leaves the train in the third city, another passenger can have the same seat from there on.

# What to build

Write the class `Train`.

- `Train(seats, stops)`: the seats have the numbers 1, 2, 3, and so on. The stops have the numbers 0, 1, 2, and so on.
- `book(name, start, end)` books one seat from the stop `start` to the stop `end`. It returns the smallest seat number that is free for the whole trip, or `None` if there is no such seat.
- `cancel(name)` gives the seat back and returns `True`. If this passenger has no booking, it returns `False`.

# The rules

- `0 <= start < end < stops` is always true.
- At a stop, passengers leave first, and then others get in. So a trip from 0 to 3 and one from 3 to 5 can have the same seat.
- Each passenger has at most one booking. If somebody already has one, `book` returns `None` and changes nothing.

# Example

```
train = Train(2, 6)
train.book("ana", 0, 3)     -> 1
train.book("bob", 2, 5)     -> 2
train.book("cris", 3, 5)    -> 1
train.book("dan", 1, 4)     -> None
train.cancel("bob")         -> True
train.book("dan", 1, 4)     -> 2
```

# What I will ask

- How long does `book` take? What would you change with 100,000 seats?
