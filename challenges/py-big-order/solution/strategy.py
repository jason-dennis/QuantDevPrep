import math


class Strategy:
    """Sells more when a lot is traded, and more when the price is higher than usual."""

    def __init__(self, shares: int, minutes: int):
        # The usual volume over the day looks like a U. Its size does not matter here.
        self.usual = [1 + 3 * (2 * m / (minutes - 1) - 1) ** 2 for m in range(minutes)]
        self.minutes = minutes
        self.average = None

    def sell(self, minute: int, price: float, last_volume: float, left: int) -> int:
        if minute == self.minutes - 1:
            return left
        self.average = price if self.average is None else self.average + 0.04 * (price - self.average)
        # Our part of what will still be traded today
        part = self.usual[minute] / sum(self.usual[minute:])
        # exp() keeps the number positive: a low price means "less", never "buy back".
        eagerness = math.exp(9 * (price - self.average))
        return min(left, round(left * min(1.0, part * eagerness)))
