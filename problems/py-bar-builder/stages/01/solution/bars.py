import numpy as np
import pandas as pd


def _sorted(trades: pd.DataFrame) -> pd.DataFrame:
    # Stable, so that trades at the same time keep their order.
    return trades.sort_values("time", kind="stable")


def time_bars(trades: pd.DataFrame, length: pd.Timedelta) -> pd.DataFrame:
    """One row for each period with trades: open, high, low, close, volume."""
    trades = _sorted(trades)
    return _bars(trades, trades["time"].dt.floor(length))


def _bars(trades: pd.DataFrame, start: pd.Series) -> pd.DataFrame:
    groups = trades.groupby(start.rename("start"))
    return groups.agg(
        open=("price", "first"), high=("price", "max"), low=("price", "min"),
        close=("price", "last"), volume=("size", "sum"),
    )
