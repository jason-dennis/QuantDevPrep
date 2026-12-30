import numpy as np


class Strategy:
    """The average of all signals, each with the sign that was right more often."""

    def __init__(self, signals: int):
        self.total = np.zeros(signals)

    def predict(self, signals: np.ndarray) -> np.ndarray:
        return signals @ np.sign(self.total)

    def learn(self, signals: np.ndarray, returns: np.ndarray) -> None:
        self.total += signals.T @ returns
