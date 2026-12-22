import math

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
