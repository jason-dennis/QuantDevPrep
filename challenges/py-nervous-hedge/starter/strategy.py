import numpy as np


class Strategy:
    def __init__(self, strike: float, volatility: float):
        self.strike = strike
        self.volatility = volatility

    def hedge(self, prices: np.ndarray, years_left: float, shares: np.ndarray) -> np.ndarray:
        """How many shares you want to have now, one number for each future."""
        return np.zeros(len(prices))
