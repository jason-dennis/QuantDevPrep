import numpy as np


class Strategy:
    """A linear regression that forgets old days and does not trust small effects."""

    KEEP = 0.998
    CAUTION = 12_000

    def __init__(self, signals: int):
        self.products = np.zeros((signals, signals))
        self.effects = np.zeros(signals)

    def predict(self, signals: np.ndarray) -> np.ndarray:
        # Without the additional diagonal, the regression would find a pattern in every noise.
        weights = np.linalg.solve(self.products + self.CAUTION * np.eye(len(self.effects)), self.effects)
        return signals @ weights

    def learn(self, signals: np.ndarray, returns: np.ndarray) -> None:
        self.products = self.KEEP * self.products + signals.T @ signals
        self.effects = self.KEEP * self.effects + signals.T @ returns
