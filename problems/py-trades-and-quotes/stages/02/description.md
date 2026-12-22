# The story

Some results look strange. In one case, the last quote was from the day before, because the connection was down. In another case, the bid was 0. Such quotes tell us nothing.

# What to build

`add_quotes` gets one more parameter:

- `add_quotes(trades, quotes, max_age=None)`. `max_age` is a `pd.Timedelta`. A quote is only used if it is not older than this at the time of the trade. If it is exactly as old as `max_age`, it is still used. With `None`, the age does not matter.

# Broken quotes

A quote is broken if one of these is true:

- `bid` or `ask` is missing (NaN).
- `bid` is 0 or negative.
- `bid` is larger than `ask`. If both are equal, the quote is fine.

Broken quotes are treated as if they were not in the table at all. So a trade gets the last quote before it that is not broken, if this one is not too old.

# The rules

- If no quote is left for a trade, `bid` and `ask` are NaN.
- Everything else is the same as in stage 1.

# Example

```
quotes                         trades
09:00:00  ABC  10.0  10.2      09:00:07  ABC  10.2  100
09:00:05  ABC   0.0  10.2
```

```
add_quotes(trades, quotes)              -> 10.0, 10.2
add_quotes(trades, quotes, 7 seconds)   -> 10.0, 10.2
add_quotes(trades, quotes, 6 seconds)   -> nan, nan
```

The quote from 09:00:05 is broken. The one before it is 7 seconds old.

# What I will ask

- Is it right to use the older quote if the newest one is broken? What else could you do?
- How would you choose `max_age`?
