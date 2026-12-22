import math
import statistics

import numpy as np
from pricer import price_asian_call, price_barrier_call, price_call, simulate_paths
from qdp_test import check, check_close


def test_compare_with_a_loop():
    normals = np.random.default_rng(3).standard_normal((200, 12))
    paths, asian, barrier = [], [], []
    dt, discount = 0.75 / 12, math.exp(-0.04 * 0.75)
    for row in normals.tolist():
        path = [80.0]
        for z in row:
            path.append(path[-1] * math.exp((0.04 - 0.3 ** 2 / 2) * dt + 0.3 * math.sqrt(dt) * z))
        paths.append(path)
        asian.append(discount * max(statistics.fmean(path[1:]) - 79, 0))
        barrier.append(discount * max(path[-1] - 79, 0) if max(path) < 95 else 0.0)
    check_close(simulate_paths(80, 0.04, 0.3, 0.75, normals), paths, 1e-8)
    for result, values in ((price_asian_call(80, 79, 0.04, 0.3, 0.75, normals), asian),
                           (price_barrier_call(80, 79, 95, 0.04, 0.3, 0.75, normals), barrier)):
        check_close((result.price, result.error), (statistics.fmean(values), statistics.stdev(values) / math.sqrt(200)), 1e-8)


def test_barrier_is_already_reached():
    normals = np.random.default_rng(4).standard_normal((50, 3))
    check_close(price_barrier_call(100, 90, 100, 0.0, 0.2, 1.0, normals).price, 0.0)
    check(price_barrier_call(100, 90, 1e9, 0.0, 0.2, 1.0, normals).price > 0)


def test_one_step_is_the_simple_option():
    normals = np.random.default_rng(5).standard_normal(500)
    simple = price_call(100, 95, 0.02, 0.25, 2.0, normals)
    asian = price_asian_call(100, 95, 0.02, 0.25, 2.0, normals.reshape(-1, 1))
    check_close((asian.price, asian.error), (simple.price, simple.error), 1e-8)


def test_many_simulations():
    normals = np.random.default_rng(6).standard_normal((100_000, 250))
    check(5 < price_asian_call(100, 100, 0.05, 0.2, 1.0, normals).price < 6.5)
