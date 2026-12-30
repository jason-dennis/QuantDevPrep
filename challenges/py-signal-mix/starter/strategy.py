import numpy as np


class Strategy:
    def __init__(self, signals: int):
        self.signals = signals

    def predict(self, signals: np.ndarray) -> np.ndarray:
        """One number for each share. The larger, the more you expect that it will rise today."""
        return np.zeros(len(signals))

    def learn(self, signals: np.ndarray, returns: np.ndarray) -> None:
        """Is called after predict, in the evening. returns: how much each share has really risen"""
