import numpy as np


def _normal_periods(prices, length: int) -> np.ndarray:
    """One row for each period, with the mean 0 and the standard deviation 1."""
    prices = np.asarray(prices, dtype=float)
    if len(prices) < length:
        return np.empty((0, length))
    periods = np.lib.stride_tricks.sliding_window_view(prices, length)
    centered = periods - periods.mean(axis=1, keepdims=True)
    constant = periods.max(axis=1, keepdims=True) == periods.min(axis=1, keepdims=True)
    deviation = np.sqrt((centered * centered).mean(axis=1, keepdims=True))
    return np.where(constant, 0.0, centered / np.where(constant, 1.0, deviation))


def distances(prices, length):
    """How different each earlier period is from the last one."""
    if length < 2:
        raise ValueError("length must be at least 2")
    periods = _normal_periods(prices, length)
    if len(periods) == 0:
        return []
    difference = periods - periods[-1]
    return np.sqrt((difference * difference).sum(axis=1)).tolist()
