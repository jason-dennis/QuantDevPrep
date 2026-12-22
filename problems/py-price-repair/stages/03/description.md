# The story

Somebody typed 1050 instead of 105.0. On this day, the share seems to rise by 900 %, and on the next day, it falls by 90 %. A single error like this can make a bad strategy look excellent. But we must not remove real jumps: after bad news, a price can fall by 40 % and stay there.

# What to build

- `find_spikes(table, threshold)` returns a DataFrame of `True` and `False` with the same index and columns as `table`. `True` means that this price is a spike.
- `remove_spikes(table, threshold)` returns a pair: a copy of the table in which all spikes are NaN, and the number of spikes as an `int`.

The parameters:

- `table`: the result of `to_table`.
- `threshold`: how large a change must be to look suspicious, for example 0.5 for 50 %. It is larger than 0.

# What is a spike?

Look at a price `b`. Let `a` be the last price of the same symbol before it and `c` the next price after it. Missing days between them are skipped. `b` is a spike if all three are true:

- It jumps: the absolute value of `b / a - 1` is larger than `threshold`.
- It comes back: the absolute value of `b / c - 1` is larger than `threshold`.
- The neighbors fit together: the absolute value of `c / a - 1` is not larger than `threshold`.

# The rules

- The first and the last price of a symbol are never spikes, because one of the neighbors is missing.
- Every price is compared with the prices in the original table. So it does not matter if a neighbor is a spike itself.
- A missing price is never a spike.
- `table` does not change.
- A table with 500 symbols and 5,000 days takes a few seconds at most.

# Example

With a threshold of 0.5:

```
100   105   1050   104   60   61
```

- 1050 is a spike. It is 900 % above 105 and about 910 % above 104, and 104 is close to 105.
- 60 is not a spike. The fall from 104 is only 42 %, and the price stays there.

`remove_spikes` returns 100, 105, nan, 104, 60, 61 and the number 1.

# What I will ask

- Two wrong prices directly follow each other. What does your function do? What would you change?
- In a live system, you do not know tomorrow's price yet. What can you do there?
