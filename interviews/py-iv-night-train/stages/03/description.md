# What is new

Whoever gets no seat can now wait until somebody cancels.

- `wait(name, start, end)` does the same as `book_with_changes`. But if there is no trip, the passenger is put at the end of the waiting list, and the method returns `None`.
- `cancel(name)` now returns a list with the names of all passengers from the waiting list who have got their seats because of this, in the order of the list. If nobody has, the list is empty. If the name is completely unknown, it returns `None`.
- `trip(name)` returns the list of tuples of a passenger who has a booking, or `None`.

# The rules

- After a cancellation, go through the waiting list once from the beginning. Whoever can get a trip now gets it at once, with the rule from stage 2. The others keep their place.
- Somebody who is waiting can also cancel. Then they are no longer on the list, and nobody gets a seat.
- Somebody who is waiting cannot book or wait a second time: the answer is `None`, and nothing changes.
- `trip` for a booking with `book` returns a list with one tuple.

# Example

```
train = Train(1, 4)
train.book("ana", 0, 3)       -> 1
train.wait("bob", 0, 3)       -> None
train.wait("cris", 0, 1)      -> None
train.wait("dan", 1, 2)       -> None
train.cancel("bob")           -> []
train.cancel("ana")           -> ["cris", "dan"]
train.trip("dan")             -> [(1, 1, 2)]
```

# What I will ask

- Why is it enough to go through the list once?
- Is it fair that a short trip can overtake a long one? What would you do in reality?
