from goal import simulate
from qdp_test import check_close, check_eq, check_raises


def test_example():
    share, error = simulate(50, 100, 0.5, lambda m: 1)
    check_close(share, 0.5, 0.025)
    check_close(error, 0.005, 0.0001)
    check_close(simulate(1, 2, 0.7, lambda m: 1)[0], 0.7, 0.025)


def test_wrong_plans():
    check_raises(ValueError, simulate, 5, 10, 0.5, lambda m: 0)
    check_raises(ValueError, simulate, 5, 10, 0.5, lambda m: m)
    check_raises(ValueError, simulate, 5, 10, 1.0, lambda m: 1)
    check_raises(ValueError, simulate, 5, 0, 0.5, lambda m: 1)
