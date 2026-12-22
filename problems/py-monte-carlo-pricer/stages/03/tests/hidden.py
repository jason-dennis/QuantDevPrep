import math
import statistics

import numpy as np
from pricer import price_asian_call_control, price_call_antithetic, simulate_paths
from qdp_test import check_close


def test_compare_pairs_with_a_loop():
    normals = np.random.default_rng(7).standard_normal(250)

    def value(z):
        return math.exp(-0.03 * 2) * max(60 * math.exp((0.03 - 0.25 ** 2 / 2) * 2 + 0.25 * math.sqrt(2) * z) - 70, 0)

    pairs = [(value(z) + value(-z)) / 2 for z in normals.tolist()]
    result = price_call_antithetic(60, 70, 0.03, 0.25, 2.0, normals)
    check_close((result.price, result.error), (statistics.fmean(pairs), statistics.stdev(pairs) / math.sqrt(250)))


def test_compare_control_with_the_formula():
    normals = np.random.default_rng(8).standard_normal((300, 6))
    discount = math.exp(-0.06 * 1.5)
    paths = simulate_paths(90, 0.06, 0.35, 1.5, normals).tolist()
    v = [discount * max(statistics.fmean(p[1:]) - 88, 0) for p in paths]
    c = [discount * p[-1] for p in paths]
    slope = statistics.linear_regression(c, v).slope
    corrected = [a - slope * (b - 90) for a, b in zip(v, c)]
    result = price_asian_call_control(90, 88, 0.06, 0.35, 1.5, normals)
    check_close((result.price, result.error),
                (statistics.fmean(corrected), statistics.stdev(corrected) / math.sqrt(300)), 1e-8)
