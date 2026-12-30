# What is new

Often, no seat is free for the whole trip, but there is always one somewhere. Some passengers do not mind if they have to change their seat on the way.

- `book_with_changes(name, start, end)` books a trip with as few changes as possible. It returns a list of tuples `(seat, start, end)`, or `None` if there is a part without any free seat.

# Which seats

- At each point, take the seat that stays free the longest from there on, but at most until the end of the trip. If several are equally good, take the smallest number.
- Stay on it until it is no longer free, or until the end of the trip. Then choose again.

This always leads to the smallest number of changes.

`cancel` gives all seats of the trip back. Somebody who already has a booking gets `None`, as before. `book` still works as in stage 1: with one seat for the whole trip.

# Example

```
train = Train(2, 6)
train.book("ana", 0, 5)                  -> 1
train.book("bob", 3, 5)                  -> 2
train.cancel("ana")                      -> True
train.book("eva", 0, 2)                  -> 1
train.book("cris", 0, 5)                 -> None
train.book_with_changes("cris", 0, 5)    -> [(2, 0, 3), (1, 3, 5)]
```

# What I will ask

- Why does this rule always find the smallest number of changes?
