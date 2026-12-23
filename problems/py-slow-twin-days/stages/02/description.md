# The story

Now the trader wants to test the idea on the past: for every period, which earlier period was the most similar one? Of course, only the past counts. A period must not be compared with days that belong to itself or that come later.

# What to build

- `twins(prices, length)` returns a list with one whole number for each period, in the order of their first days. The number is the start of the most similar earlier period, so the position of its first day in `prices`. If there is no earlier period to compare with, it is -1.

# The rules

- "Similar" means the same difference as in `distances`: the smaller, the more similar.
- An earlier period has to be over before this one begins. So with a length of 3, the period that starts at 10 can only be compared with the ones that start at 0 to 7.
- If several are equally similar, take the earliest one. Because of rounding errors, compare the squares of the differences: everything that is at most 1e-6 larger than the smallest square counts as equal.
- 3,000 prices with a length of 20 take less than about 3 seconds.
- If there are fewer than `length` prices, the list is empty. If `length` is smaller than 2, raise `ValueError`.

# Example

```
twins([1, 2, 1, 5, 5, 5, 10, 20, 10], 3)
    -> [-1, -1, -1, 0, 1, 1, 0]
```

The last period 10, 20, 10 can be compared with the periods that start at 0, 1, 2 and 3. The first one has exactly the same shape.

# What I will ask

- After normalization, there is a connection between the difference of two periods and their correlation. Which one?
- Why is it wrong to compare with periods that overlap?
