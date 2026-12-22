from collections.abc import Callable

import numpy as np
import pandas as pd

TRADING_DAYS = 252  # in one year


def crossover_signal(prices: pd.Series, fast: int, slow: int) -> pd.Series:
    """1.0 on days when the fast average is above the slow one, otherwise 0.0."""
    if not 1 <= fast < slow:
        raise ValueError("1 <= fast < slow is required")
    difference = prices.rolling(fast).mean() - prices.rolling(slow).mean()
    # A comparison with NaN is false, so the first days are 0.
    return (difference > 1e-9).astype(float)


def backtest(prices: pd.Series, signal: pd.Series, cost_bps: float) -> pd.DataFrame:
    """Position, returns, costs and the value of the account for every day."""
    # The signal of today is known only after today's price.
    position = signal.shift(1).fillna(0.0)
    gross = position * (prices / prices.shift(1) - 1).fillna(0.0)
    cost = position.diff().fillna(0.0).abs() * cost_bps / 10_000
    net = gross - cost
    return pd.DataFrame({
        "position": position, "gross": gross, "cost": cost, "net": net, "equity": (1 + net).cumprod(),
    })


def strategy_returns(prices: pd.Series, signal: pd.Series) -> pd.Series:
    """The return of the strategy on every day, without costs."""
    return backtest(prices, signal, 0.0)["gross"]


def summary(net: pd.Series) -> dict[str, float]:
    """How good and how dangerous the strategy was."""
    equity = np.concatenate([[1.0], np.cumprod(1 + net.to_numpy())])
    peak = np.maximum.accumulate(equity)
    # The position of the last peak for every day. The longest distance is the answer.
    days = np.arange(len(equity))
    last_peak = np.maximum.accumulate(np.where(equity == peak, days, 0))
    return {
        "total_return": float(equity[-1] - 1),
        "volatility": float(net.std() * np.sqrt(TRADING_DAYS)),
        "max_drawdown": float((1 - equity / peak).max()),
        "longest_drawdown": int((days - last_peak).max()),
    }


def looks_ahead(strategy: Callable[[pd.Series], pd.Series], prices: pd.Series) -> bool:
    """True if a signal changes when the prices after it are removed."""
    complete = strategy(prices.copy()).to_numpy(dtype=float)
    for days in range(1, len(prices) + 1):
        known = strategy(prices.iloc[:days].copy()).to_numpy(dtype=float)
        if not np.allclose(known, complete[:days], rtol=0, atol=1e-9, equal_nan=True):
            return True
    return False
