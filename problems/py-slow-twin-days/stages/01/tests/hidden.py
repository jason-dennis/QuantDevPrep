import math

import numpy as np
from qdp_test import check, check_close, check_eq
from twins import distances


def normal(values):
    mean = sum(values) / len(values)
    if max(values) == min(values):
        return [0.0] * len(values)
    deviation = math.sqrt(sum((v - mean) ** 2 for v in values) / len(values))
    return [(v - mean) / deviation for v in values]


def test_compare_with_the_old_rules():
    rng = np.random.default_rng(2)
    for length in (2, 3, 7, 20):
        prices = [int(p) for p in rng.integers(1, 5, 60)]
        before = list(prices)
        last = normal(prices[-length:])
        expected = [math.dist(normal(prices[i:i + length]), last) for i in range(60 - length + 1)]
        result = distances(prices, length)
        check_close(result, expected, 1e-6)
        check(all(type(v) is float for v in result))
        check_eq(prices, before)


def test_constant_prices_that_are_not_exact():
    # The mean of these three is not exactly 0.1, but the period has no shape.
    check_close(distances([0.1, 0.1, 0.1, 1, 2, 3], 3)[0], math.sqrt(3), 1e-6)
    check_close(distances([1, 2, 3, 0.1, 0.1, 0.1], 3)[0], math.sqrt(3), 1e-6)
    check_close(distances([4, 4], 2), [0.0], 1e-9)
