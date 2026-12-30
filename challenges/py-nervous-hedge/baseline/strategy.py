import math

import numpy as np

# The normal distribution function for a whole array
_cdf = np.vectorize(lambda x: 0.5 * math.erfc(-x / math.sqrt(2)))


class Strategy:
    """Always has exactly delta shares."""

    def __init__(self, strike: float, volatility: float):
        self.strike = strike
        self.volatility = volatility

    def hedge(self, prices: np.ndarray, years_left: float, shares: np.ndarray) -> np.ndarray:
        deviation = self.volatility * math.sqrt(years_left)
        return 100 * _cdf(np.log(prices / self.strike) / deviation + deviation / 2)
