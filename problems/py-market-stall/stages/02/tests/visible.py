from qdp_test import check_close, check_eq, check_raises
from stall import run_day


def test_example():
    result = run_day([10, 10, 10], [0, 0, None], [None, None, 10.1], 1, lean=0.5)
    check_close(list(result["bid"]), [9.0, 8.5, 8.0])
    check_close(list(result["ask"]), [11.0, 10.5, 10.0])
    check_eq(list(result["stock"]), [1, 2, 1])
    check_close(list(result["cash"]), [-9.0, -17.5, -7.5])


def test_limit():
    result = run_day([10] * 4, [0] * 4, [None, None, 99, None], 1, limit=2)
    check_eq(list(result["stock"]), [1, 2, 1, 2])
    check_raises(ValueError, run_day, [1], [1], [1], 1, -0.1)
    check_raises(ValueError, run_day, [1], [1], [1], 1, 0, -1)
