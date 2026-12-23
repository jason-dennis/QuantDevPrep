from qdp_test import check_close, check_eq
from stall import run_day


def test_both_in_one_step():
    result = run_day([10.0, 10.0], [9.5, 9.6], [10.5, 10.4], 0.5)
    check_eq(list(result["stock"]), [0, 0])
    check_close(list(result["cash"]), [1.0, 1.0])


def test_sell_without_stock():
    result = run_day([10, 10, 20], [None] * 3, [11, 11, None], 1)
    check_eq(list(result["stock"]), [-1, -2, -2])
    check_close(list(result["wealth"]), [1, 2, -18])


def test_empty_and_zero():
    result = run_day([], [], [], 1)
    check_eq(len(result), 0)
    check_eq(list(result.columns), ["bid", "ask", "stock", "cash", "wealth"])
    # A price of 0 is not the same as nobody.
    result = run_day([1.0], [0], [0], 0.5)
    check_eq(list(result["stock"]), [1])
