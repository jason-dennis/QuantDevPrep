import numpy as np
import pandas as pd


def _sorted(trades: pd.DataFrame) -> pd.DataFrame:
    # Stable, so that trades at the same time keep their order.
    return trades.sort_values("time", kind="stable")


def time_bars(
    trades: pd.DataFrame, length: pd.Timedelta, opens: str = "00:00", closes: str = "24:00", fill: bool = False,
) -> pd.DataFrame:
    """One row for each period with trades: open, high, low, close, volume."""
    first, last = pd.Timedelta(f"{opens}:00"), pd.Timedelta(f"{closes}:00")
    trades = _sorted(trades)
    day = trades["time"].dt.normalize()
    clock = trades["time"] - day
    is_open = (clock >= first) & (clock < last)
    trades, day, clock = trades[is_open], day[is_open], clock[is_open]
    start = day + first + (clock - first) // length * length
    bars = _bars(trades, start)
    if not fill or bars.empty:
        return bars
    offsets = pd.to_timedelta([first + i * length for i in range(-((first - last) // length))])
    every = pd.DatetimeIndex(np.concatenate([(d + offsets).to_numpy() for d in day.unique()]), name="start")
    every = every[every >= bars.index[0]].as_unit(bars.index.unit)
    bars = bars.reindex(every)
    bars["volume"] = bars["volume"].fillna(0)
    bars["close"] = bars["close"].ffill()
    for column in ("open", "high", "low"):
        bars[column] = bars[column].fillna(bars["close"])
    return bars.astype({"volume": "int64"})


def _bars(trades: pd.DataFrame, start: pd.Series) -> pd.DataFrame:
    groups = trades.groupby(start.rename("start"))
    return groups.agg(
        open=("price", "first"), high=("price", "max"), low=("price", "min"),
        close=("price", "last"), volume=("size", "sum"),
    )


def volume_bars(trades: pd.DataFrame, pieces: int) -> pd.DataFrame:
    """Bars with exactly this number of pieces each. A trade can be in several bars."""
    trades = _sorted(trades)
    price = trades["price"].to_numpy(float)
    end = trades["size"].to_numpy().cumsum()  # the number of pieces after each trade
    count = int(end[-1]) // pieces if len(end) else 0
    borders = np.arange(1, count + 1) * pieces
    # The trades that contain the first and the last piece of each bar
    first = np.searchsorted(end, borders - pieces, side="right")
    last = np.searchsorted(end, borders, side="left")
    time = trades["time"].to_numpy()
    result = pd.DataFrame({
        "start": time[first], "end": time[last], "open": price[first],
        "high": 0.0, "low": 0.0, "close": price[last], "volume": pieces,
    })
    # reduceat works on [first, last + 1) if every second result is ignored.
    if count:
        edges = np.column_stack([first, last + 1]).ravel()
        padded = np.append(price, 0.0)  # because last + 1 can be the length
        result["high"] = np.maximum.reduceat(padded, edges)[::2]
        result["low"] = np.minimum.reduceat(padded, edges)[::2]
    return result
