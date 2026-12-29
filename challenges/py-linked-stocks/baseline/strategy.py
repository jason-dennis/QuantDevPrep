class Strategy:
    """Compares the difference of the two prices with its average, and ignores the ratio."""

    def __init__(self):
        self.average = None
        self.side = 0

    def positions(self, price_a: float, price_b: float) -> tuple[float, float]:
        difference = price_b - price_a
        self.average = difference if self.average is None else self.average + 0.01 * (difference - self.average)
        if difference > self.average + 1:
            self.side = -1
        elif difference < self.average - 1:
            self.side = 1
        return -30 * self.side, 30 * self.side
