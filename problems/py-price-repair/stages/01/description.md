# The story

We get closing prices as a long list with one row for each symbol and day. The list comes from several files, so rows can be repeated, the order is random, and some days are missing. Before anybody can calculate something, we need a table with one row per day and one column per symbol.

# The input

`rows` is a pandas DataFrame with the columns:

- `date`: the day as a pandas timestamp, without a time of day.
- `symbol`: the name of the share, a text.
- `close`: the price at the end of the day, a number. It can be missing (NaN), 0 or negative.

# What to build

- `to_table(rows)` returns a new DataFrame. Its index has the days, its columns have the symbols, and the values are prices.

# The rules, in this order

- Ignore all rows on a Saturday or Sunday.
- The index contains every weekday from the first to the last day that is left, without gaps. All symbols and all rows count for this, also rows without a valid price. Public holidays are not special. They are weekdays without prices.
- The columns are all symbols that are left, in alphabetical order.
- If there are several rows for the same day and symbol, only the last one in `rows` counts. This is true even if its price is not valid.
- A price that is missing, 0 or negative is not valid. In the result, it is NaN.
- If there is no row for a day and a symbol, the value is NaN. Do not fill it with another price.
- If no row is left, the result is an empty DataFrame.

`rows` does not change. Names of the index and of the columns are not tested.

# Example

March 6, 2026 is a Friday, and March 7 is a Saturday.

```
date      symbol  close          result
March 9   XYZ     50.0                      ABC   XYZ
March 6   ABC     10.0           March 6   10.5   nan
March 6   ABC     10.5           March 9    nan  50.0
March 7   ABC     99.0           March 10   nan   nan
March 10  XYZ      0.0
```

March 10 is in the result, although its only price is not valid.

# What I will ask

- What would go wrong if you removed the bad prices before the repeated rows?
- Why is it dangerous to fill the missing prices right here?
