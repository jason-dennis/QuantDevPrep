from qdp_test import check_close, check_eq
from stall import run_day


def test_limit_zero():
    result = run_day([10, 11], [0, 0], [99, 99], 1, limit=0)
    check_eq(list(result["stock"]), [0, 0])
    check_close(list(result["wealth"]), [0, 0])


def test_negative_stock():
    result = run_day([10, 10, 10], [None, None, 9.7], [99, 99, None], 1, lean=0.4, limit=2)
    check_eq(list(result["stock"]), [-1, -2, -1])
    check_close(list(result["ask"]), [11.0, 11.4, 11.8])
    check_close(list(result["bid"]), [9.0, 9.4, 9.8])
    check_close(list(result["wealth"]), [1.0, 2.4, 2.6])


def test_at_the_limit_nothing_is_bought():
    result = run_day([10, 10], [0, 0], [None, 99], 1, limit=1)
    check_eq(list(result["stock"]), [1, 0])
    result = run_day([10, 10], [None, 0], [99, 99], 1, limit=1)
    check_eq(list(result["stock"]), [-1, 0])
