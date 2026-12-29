import math


class Strategy:
    """Learns the line between the two prices, and trades when B is far away from it."""

    KEEP = 0.995  # older prices count less and less
    WAIT = 150  # before that, we do not know enough
    FAR = 0.9  # in standard deviations

    def __init__(self):
        self.n = self.a = self.b = self.aa = self.ab = self.bb = 0.0
        self.steps = 0
        self.position = (0.0, 0.0)

    def positions(self, price_a: float, price_b: float) -> tuple[float, float]:
        alpha, beta, deviation = self._line()
        distance = price_b - alpha - beta * price_a
        # Only afterwards, so that this price does not judge itself.
        self._learn(price_a, price_b)
        if self.steps < self.WAIT or deviation <= 0:
            return self.position
        if abs(distance) > self.FAR * deviation:
            size = 100 / max(1.0, abs(beta))
            side = -1 if distance > 0 else 1
            self.position = (-side * beta * size, side * size)
        return self.position

    def _learn(self, a: float, b: float) -> None:
        a, b = a - 100, b - 100  # small numbers are more exact
        k = self.KEEP
        self.n, self.a, self.b = k * self.n + 1, k * self.a + a, k * self.b + b
        self.aa, self.ab, self.bb = k * self.aa + a * a, k * self.ab + a * b, k * self.bb + b * b
        self.steps += 1

    def _line(self) -> tuple[float, float, float]:
        """alpha, beta and the usual distance from the line"""
        if self.steps < 3:
            return 0.0, 0.0, 0.0
        a, b = self.a / self.n, self.b / self.n
        variance = self.aa / self.n - a * a
        covariance = self.ab / self.n - a * b
        if variance < 1e-9:
            return 0.0, 0.0, 0.0
        beta = covariance / variance
        rest = max(0.0, self.bb / self.n - b * b - beta * covariance)
        return b + 100 - beta * (a + 100), beta, math.sqrt(rest)
