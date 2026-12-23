import time
import tracemalloc

import numpy as np
from qdp_test import check, check_eq
from twins import twins


def test_example():
    check_eq(twins([1, 2, 1, 5, 5, 5, 10, 20, 10], 3), [-1, -1, -1, 0, 1, 1, 0])


def test_memory():
    prices = 100 + np.random.default_rng(1).normal(0, 1, 20_000).cumsum()
    tracemalloc.start()
    result = twins(prices, 20)
    _, most = tracemalloc.get_traced_memory()
    check_eq(len(result), 19_981)
    check(most < 300_000_000)
