from dataclasses import dataclass

import numpy as np


def fit_line(x: np.ndarray, y: np.ndarray) -> tuple[float, float]:
    """The intercept and the slope of the best line."""
    x = np.asarray(x, dtype=float)
    y = np.asarray(y, dtype=float)
    if x.shape != y.shape:
        raise ValueError("x and y must have the same length")
    known = ~(np.isnan(x) | np.isnan(y))
    x, y = x[known], y[known]
    if len(x) < 2 or x.max() == x.min():
        raise ValueError("two different values of x are needed")
    # Distances from the mean keep the numbers small, also if x is very large.
    dx = x - x.mean()
    slope = dx @ (y - y.mean()) / (dx @ dx)
    return float(y.mean() - slope * x.mean()), float(slope)


@dataclass(frozen=True)
class Fit:
    coefficients: np.ndarray  # the intercept first
    std_errors: np.ndarray
    t_values: np.ndarray
    r_squared: float


def fit(X: np.ndarray, y: np.ndarray) -> Fit:
    """Least squares with an intercept and any number of inputs."""
    X = np.asarray(X, dtype=float)
    y = np.asarray(y, dtype=float)
    if X.ndim != 2 or y.shape != (X.shape[0],):
        raise ValueError("X must be a table with one row for every y")
    A = np.column_stack([np.ones(len(X)), X])
    rows, columns = A.shape
    if rows <= columns:
        raise ValueError("more rows are needed")

    # The same scale for all columns, so that the rank does not depend on units.
    scale = np.sqrt((A * A).sum(axis=0))
    if (scale == 0).any():
        raise ValueError("a column contains only 0")
    Q, R = np.linalg.qr(A / scale)
    if np.abs(np.diag(R)).min() < 1e-10:
        raise ValueError("the inputs are not independent")
    inverse = np.linalg.inv(R)
    coefficients = inverse @ (Q.T @ y) / scale

    residuals = y - A @ coefficients
    unexplained = residuals @ residuals
    variance = unexplained / (rows - columns)
    std_errors = np.sqrt(variance * (inverse * inverse).sum(axis=1)) / scale
    distance = y - y.mean()
    return Fit(
        coefficients=coefficients,
        std_errors=std_errors,
        t_values=coefficients / std_errors,
        r_squared=float(1 - unexplained / (distance @ distance)),
    )


def _window_sums(values: np.ndarray, window: int) -> np.ndarray:
    total = np.concatenate([[0.0], np.cumsum(values)])
    return total[window:] - total[:-window]


def rolling_beta(x: np.ndarray, y: np.ndarray, window: int) -> np.ndarray:
    """For every position, the slope for the last `window` points."""
    x = np.asarray(x, dtype=float)
    y = np.asarray(y, dtype=float)
    if x.shape != y.shape:
        raise ValueError("x and y must have the same length")
    if window < 2:
        raise ValueError("window must be at least 2")
    result = np.full(len(x), np.nan)
    if len(x) < window:
        return result
    # The slope does not change if we move all points. Small numbers lose fewer digits.
    x = x - x.mean()
    y = y - y.mean()
    sum_x, sum_y = _window_sums(x, window), _window_sums(y, window)
    covariance = _window_sums(x * y, window) - sum_x * sum_y / window
    variance = _window_sums(x * x, window) - sum_x * sum_x / window
    result[window - 1:] = covariance / variance
    return result
