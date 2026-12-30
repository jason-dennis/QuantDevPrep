import math

import numpy as np

# The normal distribution function for a whole array
_cdf = np.vectorize(lambda x: 0.5 * math.erfc(-x / math.sqrt(2)))


class Strategy:
    """Only trades when the shares are far away from delta, and then only as much as necessary."""

    WIDTH = 0.06

    def __init__(self, strike: float, volatility: float):
        self.strike = strike
        self.volatility = volatility

    def hedge(self, prices: np.ndarray, years_left: float, shares: np.ndarray) -> np.ndarray:
        deviation = self.volatility * math.sqrt(years_left)
        d1 = np.log(prices / self.strike) / deviation + deviation / 2
        delta = 100 * _cdf(d1)
        # Where delta changes quickly, it would cost too much to follow every movement.
        gamma = np.exp(-d1 * d1 / 2) / math.sqrt(2 * math.pi) / (prices * deviation)
        band = 100 * self.WIDTH * np.minimum(1, (gamma / 0.04) ** (1 / 3))
        # Only to the border of the band, not to its middle
        return np.clip(shares, delta - band, delta + band)
