# The story

Some doors break more often than others. The technician wants to know which lockers are used the most, so that they can look at those first.

# What to build

Add one method:

- `most_used(count)` returns a list of texts, one for each locker, in the form `name(number)`. `number` is how many parcels have been put into this locker so far. `count` is the largest number of lockers in the list.

# The rules

- The locker with the largest number comes first. If several have the same number, they are in alphabetical order.
- Lockers that were never used are in the list too, with the number 0.
- If `count` is larger than the number of lockers, the list contains all of them. `count` is never negative.
- Only parcels that were really stored count. If `store` returns `None`, nothing changes. `collect` does not change the numbers.

Everything from stage 1 stays the same.

# Example

```
s = ParcelStation({"A": 10, "B": 20, "C": 20})
s.store(1, "p1", 15)   -> "B"
s.collect(2, "p1")     -> True
s.store(3, "p2", 15)   -> "B"
s.store(4, "p3", 10)   -> "A"
s.most_used(2)         -> ["B(2)", "A(1)"]
s.most_used(9)         -> ["B(2)", "A(1)", "C(0)"]
```

# What I will ask

The number of parcels is now needed for each week. What do you store?
