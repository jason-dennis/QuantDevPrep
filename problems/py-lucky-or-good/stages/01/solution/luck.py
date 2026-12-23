import numpy as np


def interval(values, statistic, level=0.95, samples=2000, seed=0) -> tuple[float, float]:
    """The range in which the statistic probably is."""
    values = np.asarray(values, dtype=float)
    if len(values) == 0:
        raise ValueError("there are no values")
    rng = np.random.default_rng(seed)
    results = [statistic(values[rng.integers(0, len(values), len(values))]) for _ in range(samples)]
    rest = (1 - level) / 2
    low, high = np.quantile(results, [rest, 1 - rest])
    return float(low), float(high)
