# The story

In the first minute of the day, there are 5,000 trades. At noon, there are 5 per minute. Two bars with the same length contain very different amounts of information. That is why some researchers use another kind of bar: each one contains the same number of traded pieces, no matter how long it takes.

# What to build

- `volume_bars(trades, pieces)` returns a DataFrame with one row for each bar. Each bar contains exactly `pieces` pieces. `trades` is as before. The sizes are whole numbers larger than 0, and `pieces` is at least 1.

# How the bars are made

- Sort the trades by time as in stage 1. Imagine that each trade is a row of single pieces with the same time and price.
- The first `pieces` pieces are the first bar, the next ones the second bar, and so on. So a large trade can belong to several bars.
- If the pieces at the end are not enough for a full bar, they are left out.

# The columns

- `start` and `end`: the time of the first and of the last piece in this bar.
- `open`, `high`, `low`, `close`: as before.
- `volume`: always `pieces`.

The index is 0, 1, 2 and so on.

# The rules

- 1,000,000 trades take less than a few seconds.
- One trade can have millions of pieces. Do not create an element for each piece.
- If there is no full bar, the result has no rows, but all columns.

# Example

`pieces` is 100.

```
time    price   size
09:00    10.0     60
09:01    10.5     30
09:07    10.2    130
09:08     9.0     50

start   end     open   high    low   close
09:00   09:07   10.0   10.5   10.0    10.2
09:07   09:07   10.2   10.2   10.2    10.2
```

After the first bar, 120 of the 130 pieces of the third trade are left. 100 of them are the second bar. The rest is 20 + 50 pieces, which is not enough.

# What I will ask

- Why can these bars be better for statistics than bars with a fixed time?
- A program calculates such bars live. What does it have to remember between two trades?
