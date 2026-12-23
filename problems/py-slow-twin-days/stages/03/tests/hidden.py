import math

import numpy as np
from qdp_test import check_eq
from twins import distances, twins


def normal(values):
    mean = sum(values) / len(values)
    if max(values) == min(values):
        return [0.0] * len(values)
    deviation = math.sqrt(sum((v - mean) ** 2 for v in values) / len(values))
    return [(v - mean) / deviation for v in values]


def test_compare_with_loops():
    rng = np.random.default_rng(4)
    for length, count in ((2, 40), (3, 90), (12, 90), (30, 45)):
        prices = [int(p) for p in rng.integers(1, 4, count)]
        shapes = [normal(prices[i:i + length]) for i in range(count - length + 1)]
        expected = []
        for i, shape in enumerate(shapes):
            squares = [sum((a - b) ** 2 for a, b in zip(shape, other)) for other in shapes[:max(0, i - length + 1)]]
            expected.append(next(k for k, s in enumerate(squares) if s <= min(squares) + 1e-6) if squares else -1)
        check_eq(twins(prices, length), expected)


def test_like_distances():
    # Many rows, so that there are several blocks.
    prices = 100 + np.random.default_rng(5).normal(0, 1, 1_500).cumsum()
    result = twins(prices, 10)
    for end in (300, 555, 1000, 1024, 1500):
        earlier = distances(prices[:end], 10)[:end - 10 - 10 + 1]
        check_eq(result[end - 10], int(np.argmin(earlier)))
