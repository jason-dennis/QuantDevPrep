import numpy as np
import pandas as pd


def event_returns(prices: pd.DataFrame, events: pd.DataFrame, before: int, after: int) -> pd.DataFrame:
    """For each event, the returns of its share around the event, without the market."""
    returns = prices / prices.shift(1) - 1
    own = returns.sub(returns.mean(axis=1), axis=0)
    # The first trading day that is not before the event
    places = prices.index.searchsorted(events["date"])
    rows = {}
    for label, symbol, place in zip(events.index, events["symbol"], places):
        if symbol not in own.columns or place - before < 1 or place + after >= len(prices):
            continue
        window = own[symbol].to_numpy()[place - before : place + after + 1]
        if not np.isnan(window).any():
            rows[label] = window
    columns = range(-before, after + 1)
    return pd.DataFrame.from_dict(rows, orient="index", columns=columns, dtype=float)


def average_effect(windows: pd.DataFrame) -> pd.DataFrame:
    """For each day around the events: the average, its standard error, t, and the sum until this day."""
    mean = windows.mean()
    error = windows.std(ddof=1) / np.sqrt(len(windows))
    return pd.DataFrame({"mean": mean, "error": error, "t": mean / error, "total": mean.cumsum()})
