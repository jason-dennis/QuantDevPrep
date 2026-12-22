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
