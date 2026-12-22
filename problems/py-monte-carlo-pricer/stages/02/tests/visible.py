import numpy as np
from pricer import price_asian_call, price_barrier_call, simulate_paths
from qdp_test import check_close

NORMALS = np.array([[1.0, -1.0], [1.0, 1.0]])


def test_paths():
    check_close(simulate_paths(100, 0.0, 0.2, 1.0, NORMALS),
                [[100, 114.044, 98.0199], [100, 114.044, 130.0613]], 1e-3)


def test_asian_option():
    check_close(price_asian_call(100, 100, 0.0, 0.2, 1.0, NORMALS).price, (6.03196 + 22.05267) / 2, 1e-3)


def test_barrier_option():
    check_close(price_barrier_call(100, 100, 120, 0.0, 0.2, 1.0, NORMALS).price, 0.0)
    check_close(price_barrier_call(100, 100, 140, 0.0, 0.2, 1.0, NORMALS).price, 30.0613 / 2, 1e-3)
