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
