# The story

At the train station, there is a wall with lockers. A driver brings a parcel and puts it into one of them. Later, somebody comes and picks it up. The station has to choose a good locker for each parcel, so that large lockers stay free for large parcels.

# What to build

Write the class `ParcelStation`.

- `ParcelStation(lockers)` creates a station. `lockers` is a dictionary with the name of every locker and its size, a whole number. All lockers are empty at the beginning.
- `store(time, parcel, size)` is called when a driver brings a parcel. It chooses a locker, puts the parcel into it and returns the name of the locker. It returns `None` if there is no locker for this parcel, or if a parcel with the same name is already in a locker. Then nothing changes.
- `collect(time, parcel)` is called when somebody picks up a parcel. If it is in a locker, the locker is empty after that, and the result is `True`. Otherwise the result is `False`.

The parameters:

- `time`: the current time in seconds. It never gets smaller from one call to the next. In this stage, you do not need it.
- `parcel`: the name of the parcel. After a parcel was collected, the same name can be used again.
- `size`: the size of the parcel, a whole number larger than 0.

# Which locker is chosen?

- It is empty, and its size is at least the size of the parcel.
- Of all these lockers, it is the smallest one. If several have the same size, it is the one whose name comes first in alphabetical order.

# The rules

- There can be no locker at all.
- A station has at most a few hundred lockers, so you may look at all of them in every call.

# Example

```
s = ParcelStation({"B": 10, "A": 10, "C": 30})
s.store(1, "p1", 5)    -> "A"
s.store(2, "p2", 10)   -> "B"
s.store(3, "p3", 10)   -> "C"
s.store(4, "p4", 1)    -> None     # everything is full
s.collect(5, "p1")     -> True
s.collect(6, "p1")     -> False
s.store(7, "p2", 5)    -> None     # p2 is still here
s.store(8, "p4", 11)   -> None     # A is too small
s.store(9, "p4", 10)   -> "A"
```

# What I will ask

What would you change for a station with 100,000 lockers?
