# The story

Many people forget their parcels, and the lockers are blocked for weeks. From now on, a parcel can have a time limit. When it is over, the parcel goes back to the sender, and the locker is free again. Nobody calls a method at that moment. It simply happens.

# What to build

- `store(time, parcel, size, keep_for=None)` gets a fourth parameter. `keep_for` is the number of seconds that the parcel stays in the locker, a whole number larger than 0. With `None`, it stays until somebody collects it.
- `returned(time)` returns a list with the names of all parcels that went back to the sender so far, in the order in which it happened. A name can be in it several times.
- `most_used(time, count)` now gets the current time as its first parameter, like all other methods.

# What happens at the end of the time?

- A parcel that was stored at `time` goes back at the moment `time + keep_for`. At this moment, it is not in the locker any more. So a call of `collect` with exactly this time returns `False`, and the locker can already be used.
- If several parcels go back at the same moment, the one that was put into its locker first comes first.
- If a parcel was collected before, nothing happens at the end of its time. This is also true if the same name was stored again in the meantime. The new parcel has its own time.

# The rules

- `time` still never gets smaller. It can jump far ahead, and then many parcels can go back at once.
- All methods first have to take care of everything that has happened up to their `time`.
- After a parcel went back, its name can be used again.
- With 200,000 calls, the whole test takes a few seconds at most. So do not look at all parcels of the past in each call.

# Example

```
s = ParcelStation({"A": 10})
s.store(0, "p1", 5, 100)   -> "A"
s.store(99, "p2", 5)       -> None
s.store(100, "p2", 5, 50)  -> "A"
s.collect(100, "p1")       -> False
s.collect(149, "p2")       -> True
s.returned(1000)           -> ["p1"]
s.most_used(1000, 1)       -> ["A(2)"]
```

# What I will ask

Why is it enough to look at the clock only when somebody calls a method?
