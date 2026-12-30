from statistics import median


class Strategy:
    """The middle one of the last prices of all sources."""

    def __init__(self, sources: int):
        self.last: list[float | None] = [None] * sources

    def estimate(self, prices: list[float | None]) -> float:
        self.last = [old if new is None else new for old, new in zip(self.last, prices)]
        known = [price for price in self.last if price is not None]
        return median(known) if known else 100
