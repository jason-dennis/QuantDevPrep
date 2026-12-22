# The story

Before Christmas, all lockers are full, and the drivers have to take many parcels back with them. Instead, a parcel should wait in a room behind the station until a locker is free.

# What to build

Add three methods:

- `store_or_wait(time, parcel, size, keep_for=None)` works like `store` and returns the name of the locker if there is one. If there is no free locker that is large enough, the parcel waits, and the result is `None`. The parameters are the same as for `store`.
- `cancel(time, parcel)` removes a parcel from the waiting ones and returns `True`. If this parcel is not waiting, it returns `False`.
- `find(time, parcel)` returns where a parcel is: the name of its locker, the text `"waiting"`, or the text `"unknown"` if it is neither in a locker nor waiting.

# What happens when a locker becomes free?

A locker becomes free when a parcel is collected or when it goes back to the sender. At exactly this moment:

- Look at the waiting parcels in the order in which they came. The first one that fits into this locker gets it. Earlier parcels that are too large keep waiting.
- Its time `keep_for` begins at this moment, and not when it came.
- The locker counts this parcel in `most_used`, as always.
- If no waiting parcel fits, the locker stays empty.

# The rules

- If several parcels go back between two calls, handle them one after the other in the order of time, and give each free locker to a waiting parcel immediately. This parcel can go back again before the next call too.
- For parcels that go back at the same moment, the order is the same as in stage 3.
- If a parcel is larger than every locker of the station, it can never get one. Then `store_or_wait` returns `None`, and it does not wait.
- `store` and `store_or_wait` return `None` and change nothing if a parcel with this name is already in a locker or waiting.
- `store` never lets a parcel wait. If there is a free locker that is large enough, it gets it, also if others are waiting. They did not fit into this locker anyway.
- `collect` returns `False` for a waiting parcel.

# Example

```
s = ParcelStation({"A": 10, "B": 5})
s.store_or_wait(0, "p1", 10, 100)  -> "A"
s.store_or_wait(1, "p2", 8, 30)    -> None
s.store_or_wait(2, "p3", 4)        -> "B"
s.store_or_wait(3, "p4", 5, 10)    -> None
s.find(4, "p2")                    -> "waiting"
s.collect(5, "p3")                 -> True
s.find(5, "p4")                    -> "B"
s.find(120, "p2")                  -> "A"
s.returned(130)                    -> ["p4", "p1", "p2"]
```

- At time 5, locker B becomes free. p2 came first, but it does not fit. So p4 gets the locker and stays until 15.
- At time 100, p1 goes back, and p2 gets locker A until 130.

# What I will ask

- The waiting list has 100,000 parcels, and most of them are too large. What does your solution do, and what would be better?
- How did your structure from stage 1 change until now? What would you do differently next time?
