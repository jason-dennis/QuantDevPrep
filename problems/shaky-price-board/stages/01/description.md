# The story

The price board has been in the program for a year. In small tests, everything works. In the real program, it sometimes shows the price of another share, and sometimes it crashes. The person who wrote it says: "It works on my computer."

# What is already there

The class `PriceBoard` in your file has several mistakes. Some of them are simple, but the worst ones use memory that does not exist any more, or that belongs to something else now. Run the code: the sanitizers show you some of them, but not all.

# What each method should do

- `set(symbol, price)` sets the price of a symbol. A new symbol is added at the end. The place of an old one does not change. `price` is larger than 0.
- `price(symbol)` returns the price, or 0 for an unknown symbol. It does not change the board.
- `remove(symbol)` removes a symbol. It returns `true`, or `false` if it was not there. The order of the others stays the same.
- `most_expensive()` returns the symbol with the highest price. If several have it, it is the first one in the board. For an empty board, it is an empty text.
- `average()` returns the average price, rounded down. For an empty board, it is 0. The sum of all prices can be larger than an `int`.
- `newest(count)` returns the last `count` symbols, the newest one first. If there are fewer, it returns all of them.
- `size()` returns the number of symbols.

# The rules

- The names and the parameters stay the same. You may change the types of results if it is necessary, and add `const`.
- `set` for an old symbol and `price` do not search through all entries.
- The text that is given to a method may be destroyed after the call.
- After a symbol was removed, it can be added again. Then it is at the end.

# Example

```
PriceBoard b;
b.set("AAA", 100); b.set("BBB", 300); b.set("CCC", 300);
b.most_expensive()     -> "BBB"
b.average()            -> 233
b.newest(2)            -> {"CCC", "BBB"}
b.remove("AAA")        -> true
b.price("CCC")         -> 300
b.price("AAA")         -> 0
```

# What I will ask

- Which of the mistakes were not found by the sanitizers? Why not?
- `std::vector<Entry>` was a bad choice for these addresses. Which containers never move their elements?
