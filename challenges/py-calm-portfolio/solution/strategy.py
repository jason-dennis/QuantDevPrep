import numpy as np


class Strategy:
    """Buys what was strong and sells what was weak, without the market, and trades slowly."""

    def __init__(self, stocks: int):
        self.current = np.zeros(stocks)

    def weights(self, returns: np.ndarray) -> np.ndarray:
        past = returns[-250:]
        market = past.mean(axis=1)
        centered = market - market.mean()
        beta = (past - past.mean(axis=0)).T @ centered / (centered @ centered)
        # What is left without the market
        own = past - np.outer(market, beta)
        risk = own.std(axis=0) + 1e-6
        age = np.arange(len(own))[::-1]
        strength = 0.985**age @ own / risk

        wanted = strength / risk
        # No matter what the market does, we want to stay calm.
        wanted -= beta * (wanted @ beta) / (beta @ beta)
        wanted /= np.abs(wanted).sum()
        # Only a small step each day, because every change costs money.
        self.current = self.current + 0.15 * (wanted - self.current)
        return self.current
