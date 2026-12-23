import math

import numpy as np
from qdp_test import check, check_eq
from twins import twins


def normal(values):
    mean = sum(values) / len(values)
    if max(values) == min(values):
        return [0.0] * len(values)
    deviation = math.sqrt(sum((v - mean) ** 2 for v in values) / len(values))
    return [(v - mean) / deviation for v in values]


def test_compare_with_loops():
    rng = np.random.default_rng(3)
    for length in (2, 3, 5, 12):
        # Few different prices, so that there are many equal shapes.
        prices = [int(p) for p in rng.integers(1, 4, 70)]
        shapes = [normal(prices[i:i + length]) for i in range(70 - length + 1)]
        expected = []
        for i, shape in enumerate(shapes):
            squares = [sum((a - b) ** 2 for a, b in zip(shape, other)) for other in shapes[:max(0, i - length + 1)]]
            expected.append(next(k for k, s in enumerate(squares) if s <= min(squares) + 1e-6) if squares else -1)
        result = twins(prices, length)
        check_eq(result, expected)
        check(all(type(v) is int for v in result))
