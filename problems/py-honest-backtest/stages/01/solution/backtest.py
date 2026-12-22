import pandas as pd


def crossover_signal(prices: pd.Series, fast: int, slow: int) -> pd.Series:
    """1.0 on days when the fast average is above the slow one, otherwise 0.0."""
    if not 1 <= fast < slow:
        raise ValueError("1 <= fast < slow is required")
    difference = prices.rolling(fast).mean() - prices.rolling(slow).mean()
    # A comparison with NaN is false, so the first days are 0.
    return (difference > 1e-9).astype(float)


def strategy_returns(prices: pd.Series, signal: pd.Series) -> pd.Series:
    """The return of the strategy on every day."""
    # The signal of today is known only after today's price.
    position = signal.shift(1).fillna(0.0)
    return position * (prices / prices.shift(1) - 1).fillna(0.0)
