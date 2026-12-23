from bisect import bisect_left, insort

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


def best_prices(updates: pd.DataFrame) -> pd.DataFrame:
    """The best bid and ask with their sizes after each update."""
    bids, asks = _Side(1), _Side(-1)
    rows = []
    for side, price, size in zip(updates["side"], updates["price"], updates["size"]):
        (bids if side == "buy" else asks).set(price, size)
        rows.append(bids.best() + asks.best())
    result = pd.DataFrame(rows, columns=["bid", "bid_size", "ask", "ask_size"], index=updates.index)
    result.insert(0, "time", updates["time"])
    return result
