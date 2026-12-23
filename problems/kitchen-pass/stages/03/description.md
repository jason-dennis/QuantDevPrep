# The story

A waiter who has waited for a minute wants to clean the tables instead. And when there are ten dishes on the counter, a strong waiter does not want to go ten times. In a program, taking many elements with one lock is often much faster.

# What to build

- `std::optional<T> pop_for(std::chrono::nanoseconds patience)` is like `pop`, but waits for at most this time. If there is still no dish after that, it returns `nullopt`. With a patience of 0, it does not wait at all. The patience is never negative and at most one hour.
- `std::vector<T> pop_many(std::size_t most)` waits until there is at least one dish. Then it takes all the dishes that are there, but not more than `most`, and returns them, the oldest one first. It does not wait for more dishes. If the restaurant is closed and the counter is empty, it returns an empty vector. If `most` is 0, it returns an empty vector immediately.

# The rules

- All dishes of one `pop_many` are next to each other in the order of the counter. No other waiter gets one in between.
- After `pop_many`, there can be room for several cooks. All who now have room must be able to continue.
- Everything from the stages 1 and 2 is still true.

# Example

```
KitchenPass<int> pass(4);
pass.pop_for(0ns)     -> nullopt
push 1, 2, 3, 4                    // two more cooks wait with 5 and 6
pass.pop_many(3)      -> {1, 2, 3}
                                   // now both cooks can continue
pass.size()           -> 3
```

# What I will ask

- `pop_for` returns `nullopt` in two different situations. How would you show the difference to the user?
- Is it a problem if you wake too many threads? And too few?
