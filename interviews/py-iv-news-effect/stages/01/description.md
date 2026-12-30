# The story

A company says that it will earn more than expected. Does the share rise only on this day, or also on the days after? If yes, one could earn money with it. To find out, researchers take many such events, put them on top of each other so that all of them are on day 0, and look at the days around them. This is called an event study.

# What to build

Write the function `event_returns(prices, events, before, after)`.

- `prices` is a DataFrame. Its index are the trading days, sorted. Each column is a share, and the values are the closing prices.
- `events` is a DataFrame with the columns `date` and `symbol`. Its index has one unique label for each event.
- `before` and `after` say how many days before and after the event you want.

It returns a DataFrame with one row for each event, with the same label as in `events`, in the same order. The columns are the whole numbers from `-before` to `after`. 0 is the day of the event.

# What is in the table

- The return of a day is the price divided by the price of the trading day before, minus 1.
- From each return, subtract the average return of all shares on the same day. So a day on which everything rises does not look like good news. A missing price is left out of the average.

# The rules

- If the event is on a day without trading, such as a Sunday, the next trading day is day 0.
- Leave an event out if one of its days is not in the data, if one of its returns is missing, or if the share is unknown.
- If a price is missing, the returns of this day and of the next one are missing.
- Without any usable event, the result has all columns but no rows.
- `prices` and `events` must not be changed.

# Example

```
prices       A    B       events    date   symbol
Mon        100   50       0         Tue    A
Tue        110   50       1         Mon    B
Wed        110   51

event_returns(prices, events, 0, 1)
      0      1
0  0.05  -0.01
```

On Tuesday, A rises by 10 percent and the average is 5. The event of Monday is left out, because there is no return on the first day.

# What I will ask

- Why do we subtract the market? When is a simple average not good enough?
