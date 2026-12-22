# The story

The traders have a new question every few minutes: which shares were traded the most in the last hour, or yesterday, or this morning?

# What to build

Add one method:

- `std::vector<std::string> busiest(std::int64_t from, std::int64_t to, std::size_t count) const` returns the symbols with the largest volume. `from` and `to` are the time range, with the same meaning as in `volume`. `count` is how many symbols the result has at most.

# The rules

- The symbol with the largest volume comes first. If two symbols have the same volume, they are in alphabetical order.
- Symbols whose volume in this time is 0 are not in the result. So it can have fewer than `count` entries.
- If `count` is 0 or `from` is larger than `to`, the result is empty.
- The time may depend on the number of different symbols, but not on the number of trades. The tests have 300,000 trades of 10 symbols and ask 20,000 times.

# Example

```
TradeArchive a({{"C", 1, 1, 5}, {"A", 2, 1, 3},
                {"B", 3, 1, 5}, {"A", 9, 1, 100}});
a.busiest(1, 3, 2)   -> {"B", "C"}
a.busiest(1, 9, 2)   -> {"A", "B"}
a.busiest(2, 3, 10)  -> {"B", "A"}
a.busiest(4, 8, 10)  -> {}
```

In the first call, B and C both have a volume of 5, and B comes first in the alphabet.

# What I look at

How much new code do you need? If the class has a good structure after stage 1, it is only a few lines.

# What I will ask

What would you do if there were a million symbols and we only wanted the top three?
