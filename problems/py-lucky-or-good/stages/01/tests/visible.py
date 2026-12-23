import numpy as np
from luck import interval
from qdp_test import check, check_close, check_eq, check_raises


def test_constant_values():
    check_eq(interval([5.0, 5.0, 5.0], np.mean), (5.0, 5.0))


def test_mean_of_many_values():
    values = np.random.default_rng(1).normal(0, 1, 1000)
    low, high = interval(values, np.mean)
    error = values.std() / np.sqrt(1000)
    check_close(low, values.mean() - 1.96 * error, 0.01)
    check_close(high, values.mean() + 1.96 * error, 0.01)
    check_eq(interval(values, np.mean, seed=3), interval(values, np.mean, seed=3))


def test_empty():
    check_raises(ValueError, interval, [], np.mean)
