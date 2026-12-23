import numpy as np
import pandas as pd


def _draw(rng, days: int, block: int) -> np.ndarray:
    """Positions of the days of one new year. After the last day comes the first one."""
    starts = rng.integers(0, days, -(-days // block))
    return ((starts[:, None] + np.arange(block)) % days).ravel()[:days]


def interval(values, statistic, level=0.95, samples=2000, seed=0, block=1) -> tuple[float, float]:
    """The range in which the statistic probably is."""
    values = np.asarray(values, dtype=float)
    if len(values) == 0:
        raise ValueError("there are no values")
    if not 1 <= block <= len(values):
        raise ValueError("the block does not fit")
    rng = np.random.default_rng(seed)
    results = [statistic(values[_draw(rng, len(values), block)]) for _ in range(samples)]
    rest = (1 - level) / 2
    low, high = np.quantile(results, [rest, 1 - rest])
    return float(low), float(high)


def luck_probability(returns: pd.DataFrame, samples=2000, seed=0, block=1) -> pd.Series:
    """For each strategy: how often is the best of all useless strategies at least as good?"""
    if len(returns) == 0 or returns.shape[1] == 0:
        raise ValueError("there are no values")
    if not 1 <= block <= len(returns):
        raise ValueError("the block does not fit")
    values = returns.to_numpy(float)
    score = _score(values)
    # The same strategies, but without any real profit
    useless = values - values.mean(axis=0)
    rng = np.random.default_rng(seed)
    best = np.array([_score(useless[_draw(rng, len(values), block)]).max() for _ in range(samples)])
    better = (best[:, None] >= score).sum(axis=0)
    return pd.Series((1 + better) / (1 + samples), index=returns.columns)


def _score(values: np.ndarray) -> np.ndarray:
    """Mean divided by standard deviation for each column, and 0 for a constant column."""
    varies = values.max(axis=0) - values.min(axis=0) > 1e-12
    deviation = np.where(varies, values.std(axis=0), 1.0)
    return np.where(varies, values.mean(axis=0) / deviation, 0.0)
