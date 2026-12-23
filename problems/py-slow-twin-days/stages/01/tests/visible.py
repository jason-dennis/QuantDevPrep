import numpy as np
from qdp_test import check_close, check_eq, check_raises
from twins import distances


def test_example():
    result = distances([1, 2, 1, 5, 5, 5, 10, 20, 10], 3)
    check_close(result, [0.0, 3.1875149, 1.7320508, 1.7320508, 3.0, 2.6709349, 0.0], 1e-6)


def test_many_prices():
    prices = 100 + np.random.default_rng(1).normal(0, 1, 200_000).cumsum()
    result = distances(prices, 50)
    check_eq(len(result), 199_951)
    check_close(result[-1], 0.0, 1e-6)


def test_short():
    check_eq(distances([1, 2], 3), [])
    check_raises(ValueError, distances, [1, 2, 3], 1)
