import math
import statistics

import numpy as np
from pricer import price_call
from qdp_test import check, check_close


def test_compare_with_a_loop():
    normals = np.random.default_rng(2).standard_normal(300)
    values = [math.exp(-0.03 * 0.5) * max(50 * math.exp((0.03 - 0.4 ** 2 / 2) * 0.5 + 0.4 * math.sqrt(0.5) * z) - 48, 0)
              for z in normals.tolist()]
    result = price_call(50, 48, 0.03, 0.4, 0.5, normals)
    check_close((result.price, result.error), (statistics.fmean(values), statistics.stdev(values) / math.sqrt(300)))
    check(type(result.price) is float and type(result.error) is float)


def test_input_is_not_changed():
    normals = np.array([0.5, -0.5])
    price_call(100, 100, 0.05, 0.2, 1.0, normals)
    check_close(normals, [0.5, -0.5])


def test_option_that_never_pays():
    result = price_call(100, 1e9, 0.05, 0.2, 1.0, np.array([0.5, -0.5, 1.0]))
    check_close((result.price, result.error), (0.0, 0.0))
