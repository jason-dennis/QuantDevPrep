# The story

A probability alone does not help the trader. Before every single try, they ask: which venue should I use now? The answer has to come immediately.

# What to build

Write the class `FillPlanner`. It calculates everything once and then only answers questions. `best_chance` stays as it is.

- `FillPlanner(venues, max_lots, max_tries)` prepares the answers. `venues` has the same meaning as in stage 1. `max_lots` and `max_tries` are the largest numbers that somebody will ask for. It throws `std::invalid_argument` if one of them is negative.
- `double chance(int lots, int tries) const` returns the same as `best_chance` with these numbers.
- `std::optional<std::size_t> next_venue(int lots, int tries) const` returns the index of the venue for the next try. `lots` is how many lots are still missing, and `tries` is how many tries are left, including this one.

# The rules

- `next_venue` returns the venue with the best chance. If several venues are equally good, it is the one with the smallest index. Two chances count as equal if they differ by at most 1e-12, because this can be a rounding error.
- `next_venue` returns `nullopt` if `lots` is 0, or if there is no chance to win.
- Both methods throw `std::out_of_range` if `lots` or `tries` is negative or larger than its maximum.
- The constructor may take some time. After that, one million questions must be answered in less than a second.

# Example

With the two venues from stage 1:

```
FillPlanner p(venues, 10, 10);
p.chance(2, 2)      -> 0.75
p.next_venue(2, 2)  -> 1
p.next_venue(1, 1)  -> 0
p.next_venue(5, 2)  -> nullopt    // at most 4 are possible
p.next_venue(0, 3)  -> nullopt    // nothing is missing
p.chance(11, 1)     -> std::out_of_range
```

# What I will ask

- How much memory does it need for 2,000 lots and 2,000 tries?
- What would you do if the probabilities change during the day?
