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
