import numpy as np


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
