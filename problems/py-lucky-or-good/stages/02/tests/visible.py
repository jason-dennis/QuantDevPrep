import numpy as np
from luck import interval
from qdp_test import check, check_eq, check_raises


def series(n, seed):
    rng = np.random.default_rng(seed)
    values = [0.0]
    for step in rng.normal(0, 1, n - 1):
        values.append(0.8 * values[-1] + step)
    return np.array(values)


def test_neighbors_stay_together():
    def check_sample(sample):
        steps = np.diff(sample) % 10
        # Within a block, the next value is always one larger.
        check_eq([int(s) for s in steps[[0, 1, 3, 4, 6, 7]]], [1] * 6)
        return 0.0

    interval(np.arange(10.0), check_sample, samples=200, block=3)


def test_the_range_is_wider():
    values = series(2000, 4)
    a, b = interval(values, np.mean, samples=1000)
    c, d = interval(values, np.mean, samples=1000, block=25)
    check(2 * (b - a) < d - c < 4 * (b - a))


def test_blocks_that_do_not_fit():
    check_raises(ValueError, interval, [1.0, 2.0], np.mean, 0.95, 10, 0, 3)
    check_raises(ValueError, interval, [1.0, 2.0], np.mean, 0.95, 10, 0, 0)
