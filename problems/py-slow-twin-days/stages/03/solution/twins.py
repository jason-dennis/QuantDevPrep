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


def twins(prices, length, block=256):
    """For each period the start of the most similar earlier one, or -1."""
    if length < 2:
        raise ValueError("length must be at least 2")
    periods = _normal_periods(prices, length)
    count = len(periods)
    sizes = np.einsum("ij,ij->i", periods, periods)
    result = []
    for begin in range(0, count, block):
        end = min(count, begin + block)
        # No row of this block needs a later column than this.
        columns = max(0, end - length)
        if columns == 0:
            result += [-1] * (end - begin)
            continue
        products = periods[begin:end] @ periods[:columns].T
        squares = sizes[begin:end, None] + sizes[None, :columns] - 2 * products
        allowed = np.arange(columns)[None, :] <= np.arange(begin, end)[:, None] - length
        result += _first_smallest(np.where(allowed, squares, np.inf)).tolist()
    return result


def _first_smallest(squares: np.ndarray) -> np.ndarray:
    """The first position in each row that is as small as the smallest one, except for rounding."""
    smallest = squares.min(axis=1, keepdims=True)
    position = np.argmax(squares <= smallest + 1e-6, axis=1)
    return np.where(np.isinf(smallest[:, 0]), -1, position)
