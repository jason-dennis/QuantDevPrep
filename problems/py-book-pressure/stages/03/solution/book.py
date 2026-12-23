import math
from bisect import bisect_left, insort

import numpy as np
import pandas as pd


class _Side:
    """The prices of one side. The best one is the last one in the list."""

    def __init__(self, sign: int):
        self._sign = sign  # 1 for buyers, -1 for sellers, whose best price is the lowest
        self._keys: list[float] = []
        self._sizes: dict[float, int] = {}

    def set(self, price: float, size: int) -> None:
        key = price * self._sign
        if size == 0:
            if self._sizes.pop(key, None) is not None:
                del self._keys[bisect_left(self._keys, key)]
            return
        if key not in self._sizes:
            insort(self._keys, key)
        self._sizes[key] = size

    def best(self) -> tuple[float, int]:
        if not self._keys:
            return float("nan"), 0
        key = self._keys[-1]
        return key * self._sign, self._sizes[key]

    def size_of_best(self, levels: int) -> int:
        return sum(self._sizes[key] for key in self._keys[-levels:])


def best_prices(updates: pd.DataFrame, levels: int = 1) -> pd.DataFrame:
    """The best bid and ask with their sizes after each update, and the pressure."""
    if levels < 1:
        raise ValueError("levels must be at least 1")
    bids, asks = _Side(1), _Side(-1)
    rows = []
    for side, price, size in zip(updates["side"], updates["price"], updates["size"]):
        (bids if side == "buy" else asks).set(price, size)
        (bid, bid_size), (ask, ask_size) = bids.best(), asks.best()
        middle = fair = pressure = math.nan
        if bid_size and ask_size:
            middle = (bid + ask) / 2
            fair = (bid * ask_size + ask * bid_size) / (bid_size + ask_size)
            buying, selling = bids.size_of_best(levels), asks.size_of_best(levels)
            pressure = (buying - selling) / (buying + selling)
        rows.append((bid, bid_size, ask, ask_size, middle, fair, pressure))
    names = ["bid", "bid_size", "ask", "ask_size", "middle", "fair", "pressure"]
    result = pd.DataFrame(rows, columns=names, index=updates.index)
    result.insert(0, "time", updates["time"])
    return result


def pressure_report(prices: pd.DataFrame, wait: pd.Timedelta, groups: int = 5) -> pd.DataFrame:
    """How the middle price moves after different kinds of pressure."""
    if groups < 1:
        raise ValueError("groups must be at least 1")
    prices = prices.dropna(subset=["middle", "pressure"])
    # Of several rows with the same time, only the last one was really there.
    prices = prices.drop_duplicates("time", keep="last")
    time = prices["time"].to_numpy()
    middle = prices["middle"].to_numpy(float)
    if len(prices):
        later = time + wait.to_timedelta64()
        known = later <= time[-1]
        change = middle[np.searchsorted(time, later[known], side="right") - 1] - middle[known]
        # From -1 to 1 in equal parts. The value 1 belongs to the last one.
        position = (prices["pressure"].to_numpy(float)[known] + 1) / 2 * groups
        group = np.minimum(np.floor(position + 1e-9), groups - 1).astype(int)
    else:
        change, group = np.empty(0), np.empty(0, dtype=int)
    table = pd.DataFrame({"group": group, "change": change, "up": change > 0, "down": change < 0})
    parts = table.groupby("group")
    every = pd.RangeIndex(groups, name="group")
    return pd.DataFrame({
        "count": parts.size().reindex(every, fill_value=0),
        "mean_change": parts["change"].mean().reindex(every),
        "up": parts["up"].mean().reindex(every),
        "down": parts["down"].mean().reindex(every),
    })
