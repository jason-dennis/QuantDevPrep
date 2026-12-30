from statistics import median


class Strategy:
    """Learns how good each source is, and trusts the good ones more."""

    def __init__(self, sources: int):
        self.last: list[float | None] = [None] * sources
        self.offset = [0.0] * sources
        self.square = [0.04] * sources  # the average squared distance from the estimate
        self.repeated = [0] * sources
        self.value = None
        self.unsure = 1.0  # the variance of our own estimate

    def estimate(self, prices: list[float | None]) -> float:
        for s, price in enumerate(prices):
            if price is not None:
                self.repeated[s] = self.repeated[s] + 1 if price == self.last[s] else 0
                self.last[s] = price
        if self.value is None:
            known = [price for price in self.last if price is not None]
            if len(known) < 3:
                return known[0] if known else 100
            self.value = median(known)

        fresh = [(price - self.offset[s], s) for s, price in enumerate(prices) if price is not None and self.repeated[s] < 2]
        self.unsure += 0.045**2
        if len(fresh) >= 3:
            middle = median(price for price, _ in fresh)
            # All others have moved, so this is a real jump and not a wrong price.
            if abs(middle - self.value) > 0.6:
                self.value, self.unsure = middle, 0.05
        for price, s in fresh:
            distance = price - self.value
            if abs(distance) > 1 and abs(distance) > 5 * self.square[s] ** 0.5:
                continue
            # The better a source, the more we follow it.
            step = self.unsure / (self.unsure + self.square[s])
            self.value += step * distance
            self.unsure *= 1 - step
            self.square[s] += 0.01 * (distance * distance - self.square[s])
            self.offset[s] += 0.004 * distance
        # Nobody knows the truth, but all offsets together should be 0.
        mean = sum(self.offset) / len(self.offset)
        self.offset = [offset - mean for offset in self.offset]
        return self.value
