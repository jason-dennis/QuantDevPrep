import pandas as pd

TRADING_DAYS = 252  # in one year


def sharpe_ratio(returns: pd.Series, risk_free: float = 0.0) -> float:
    """The annualized Sharpe ratio of daily returns."""
    return 0.0
