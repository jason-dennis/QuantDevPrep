# The story

Nobody wants to read single trades. We want a table: how much was traded in each week, and at what average price? Sometimes it is a week, sometimes three days, so the length of a window is a parameter.

# What to build

Add one class and one function:

```
@dataclass(frozen=True)
class Window:
    symbol: str
    first_day: date
    last_day: date
    trades: int
    volume: int
    vwap: float

def summarize(trades: list[Trade], days: int) -> list[Window]
```

- `summarize(trades, days)` divides the time into windows and returns one `Window` for each symbol and each window in which this symbol was traded. `trades` is a list of `Trade` objects in any order. `days` is the length of a window in days. It raises a `ValueError` if `days` is smaller than 1.

The fields of a `Window`:

- `symbol`: the symbol that this entry is about.
- `first_day` and `last_day`: the first and the last day of the window. Both belong to it. With `days` 1, they are the same.
- `trades`: the number of trades of this symbol in the window.
- `volume`: the sum of their quantities.
- `vwap`: the volume-weighted average price. This is the sum of price times quantity, divided by the volume.

# How the time is divided

- The first window begins on the day of the earliest trade in the whole list, for all symbols together.
- Every window has exactly `days` days, and the next one begins on the day after it. All days count, also weekends.
- The day of a trade is its date in UTC.

# The rules

- If a symbol has no trade in a window, there is no entry for it.
- The result is ordered by symbol, and for the same symbol by `first_day`.
- For an empty list of trades, the result is empty.

# Example

There are three trades: ABC on March 2 with 10 pieces for 100, ABC on March 4 with 30 pieces for 104, and XYZ on March 5 with 5 pieces for 50. With `days` 3, the first window is March 2 to 4, and the second one is March 5 to 7.

```
summarize(trades, 3)
  -> Window("ABC", March 2, March 4, 2, 40, 103.0)
     Window("XYZ", March 5, March 7, 1, 5, 50.0)
```

The VWAP of ABC is (100 * 10 + 104 * 30) / 40 = 103.

# What I will ask

- What changes if the windows should always begin on a Monday?
- How would you do this in pandas, and which version do you prefer?
