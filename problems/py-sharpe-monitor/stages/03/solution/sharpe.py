import math

import numpy as np
import pandas as pd

TRADING_DAYS = 252  # in one year


def sharpe_ratio(returns: pd.Series, risk_free: float = 0.0) -> float:
    """The annualized Sharpe ratio of daily returns."""
    returns = returns.dropna()
    # The standard deviation of equal numbers is often a tiny number and not 0.
    if len(returns) < 2 or returns.max() == returns.min():
        return math.nan
    excess = returns.mean() - risk_free / TRADING_DAYS
    return float(excess / returns.std() * math.sqrt(TRADING_DAYS))


def _ratio(windows) -> pd.Series:
    """The ratio for every window, and NaN where all returns are equal."""
    ratio = windows.mean() / windows.std() * math.sqrt(TRADING_DAYS)
    varies = windows.max() > windows.min()
    return ratio.where(varies, np.nan)


def rolling_sharpe(returns: pd.Series, window: int) -> pd.Series:
    """For every row, the Sharpe ratio of the last `window` rows."""
    if window < 2:
        raise ValueError("window must be at least 2")
    return _ratio(returns.rolling(window))


def calendar_sharpe(returns: pd.Series, days: int, min_returns: int) -> pd.Series:
    """For every date, the Sharpe ratio of the last `days` calendar days."""
    if days < 1 or min_returns < 2:
        raise ValueError("days must be at least 1, and min_returns at least 2")
    return _ratio(returns.rolling(f"{days}D", min_periods=min_returns))


def weak_periods(ratios: pd.Series, limit: float) -> list[tuple[pd.Timestamp, pd.Timestamp]]:
    """The first and the last date of every period in which the ratio is below the limit."""
    ratios = ratios.dropna()
    below = ratios < limit
    period = (below != below.shift()).cumsum()
    return [(group.index[0], group.index[-1]) for _, group in ratios[below].groupby(period[below])]
