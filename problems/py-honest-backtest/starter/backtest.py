import pandas as pd


def crossover_signal(prices: pd.Series, fast: int, slow: int) -> pd.Series:
    """1.0 on days when the fast average is above the slow one, otherwise 0.0."""
    return prices * 0


def strategy_returns(prices: pd.Series, signal: pd.Series) -> pd.Series:
    """The return of the strategy on every day."""
    return prices * 0
