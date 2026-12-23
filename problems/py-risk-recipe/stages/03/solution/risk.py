import numpy as np
import pandas as pd


def covariance(returns: pd.DataFrame, half_life: float) -> pd.DataFrame:
    """Covariances in which recent days count more."""
    if half_life <= 0:
        raise ValueError("half_life must be larger than 0")
    complete = returns.dropna()
    if len(complete) < 2:
        raise ValueError("there are fewer than 2 complete days")
    values = complete.to_numpy(float)
    age = np.arange(len(values))[::-1]
    weights = 0.5 ** (age / half_life)
    weights = weights / weights.sum()
    centered = values - weights @ values
    result = (centered * weights[:, None]).T @ centered
    result = (result + result.T) / 2
    return pd.DataFrame(result, index=returns.columns, columns=returns.columns)


def is_possible(matrix: pd.DataFrame) -> bool:
    """Whether this can be a covariance matrix: symmetric, and no mix has a negative variance."""
    values = matrix.to_numpy(float)
    size = np.abs(values).max(initial=0.0)
    if np.abs(values - values.T).max(initial=0.0) > 1e-9 * size:
        return False
    return bool(np.linalg.eigvalsh(values).min(initial=0.0) >= -1e-9 * size)


def repair(correlation: pd.DataFrame, smallest: float = 0.0) -> pd.DataFrame:
    """A possible correlation matrix that is close to this one."""
    eigenvalues, vectors = np.linalg.eigh(correlation.to_numpy(float))
    values = vectors @ np.diag(np.maximum(eigenvalues, smallest)) @ vectors.T
    scale = np.sqrt(np.diag(values))
    values = values / np.outer(scale, scale)
    values = (values + values.T) / 2
    np.fill_diagonal(values, 1.0)
    return pd.DataFrame(values, index=correlation.index, columns=correlation.columns)


def volatility(weights: pd.Series, matrix: pd.DataFrame) -> float:
    """The standard deviation of this mix."""
    w = _in_order(weights, matrix)
    return float(np.sqrt(max(0.0, w @ matrix.to_numpy(float) @ w)))


def safest_mix(matrix: pd.DataFrame) -> pd.Series:
    """The weights with the sum 1 and the smallest variance. They can be negative."""
    solution = np.linalg.solve(matrix.to_numpy(float), np.ones(len(matrix)))
    return pd.Series(solution / solution.sum(), index=matrix.index)


def risk_shares(weights: pd.Series, matrix: pd.DataFrame) -> pd.Series:
    """Which part of the variance comes from which share. The sum is 1."""
    w = _in_order(weights, matrix)
    parts = w * (matrix.to_numpy(float) @ w)
    return pd.Series(parts / parts.sum(), index=matrix.index)


def _in_order(weights: pd.Series, matrix: pd.DataFrame) -> np.ndarray:
    if set(weights.index) != set(matrix.index) or len(weights) != len(matrix):
        raise ValueError("weights and matrix have different names")
    return weights.reindex(matrix.index).to_numpy(float)
