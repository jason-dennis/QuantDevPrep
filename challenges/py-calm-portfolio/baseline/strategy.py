import numpy as np


class Strategy:
    """Keeps the money at home."""

    def __init__(self, stocks: int):
        self.stocks = stocks

    def weights(self, returns: np.ndarray) -> np.ndarray:
        return np.zeros(self.stocks)
