# The story

A program that uses our bars crashed because a bar was missing: between 12:05 and 12:10, there was no trade. Also, there are strange trades at night that do not belong to the normal trading day. So we need trading hours, and a bar for every period.

# What to build

`time_bars` gets three more parameters:

- `opens="00:00"` and `closes="24:00"`: the trading hours of each day, as a text with hours and minutes. Only trades from `opens` on and before `closes` count. All others are ignored.
- `fill=False`: whether periods without a trade get a bar too.

# The periods

- The first period of a day now begins at `opens`, not at midnight. With 60 minutes and `opens="09:30"`, the bars begin at 09:30, 10:30 and so on.
- `closes` is later than `opens`. If the last period does not fit completely, it is just shorter.
- `length` can now have any length larger than 0.

# If `fill` is true

- There is a bar for every period within the trading hours, for each day on which there was at least one trade within the trading hours. Days without such a trade get no bars at all, for example weekends.
- The result begins with the first bar that has a trade. Periods before it are left out.
- A bar without a trade has the volume 0. Its open, high, low and close are the close of the bar before it, even if this was on another day.
- `volume` contains whole numbers.

# Example

The trades are at 09:40 for 10.0, at 11:35 for 11.0, both with 100 pieces, and one at 20:00.

```
time_bars(trades, 60 minutes, "09:30", "13:00", fill=True)

start    open   high    low  close   volume
09:30    10.0   10.0   10.0   10.0      100
10:30    10.0   10.0   10.0   10.0        0
11:30    11.0   11.0   11.0   11.0      100
12:30    11.0   11.0   11.0   11.0        0
```

The last bar stands for only 30 minutes.

# What I will ask

- Would it be right to fill the gaps with the price of the next trade?
- On one night of the year, the clocks change. What could go wrong with your periods?
