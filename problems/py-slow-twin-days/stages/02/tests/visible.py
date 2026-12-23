import numpy as np
from qdp_test import check_eq, check_raises
from twins import twins


def test_example():
    check_eq(twins([1, 2, 1, 5, 5, 5, 10, 20, 10], 3), [-1, -1, -1, 0, 1, 1, 0])


def test_short():
    check_eq(twins([1, 2], 3), [])
    check_eq(twins([1, 2, 3], 3), [-1])
    check_raises(ValueError, twins, [1, 2, 3], 1)


def test_3000_prices():
    prices = 100 + np.random.default_rng(1).normal(0, 1, 3_000).cumsum()
    check_eq(len(twins(prices, 20)), 2_981)
