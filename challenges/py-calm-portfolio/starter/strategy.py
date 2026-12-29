import numpy as np


class Strategy:
    def __init__(self, stocks: int):
        self.stocks = stocks

    def weights(self, returns: np.ndarray) -> np.ndarray:
        """Which part of the money goes into each share for the next day."""
        return np.zeros(self.stocks)
