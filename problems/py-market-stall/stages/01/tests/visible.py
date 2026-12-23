from qdp_test import check_close, check_eq, check_raises
from stall import run_day


def test_example():
    result = run_day([10, 12, 12], [8, None, 11], [None, 14, 12], 1)
    check_eq(list(result.columns), ["bid", "ask", "stock", "cash", "wealth"])
    check_close(list(result["bid"]), [9, 11, 11])
    check_close(list(result["ask"]), [11, 13, 13])
    check_eq(list(result["stock"]), [1, 0, 1])
    check_close(list(result["cash"]), [-9, 4, -7])
    check_close(list(result["wealth"]), [1, 4, 5])


def test_errors():
    check_raises(ValueError, run_day, [1.0], [None], [None], 0)
    check_raises(ValueError, run_day, [1.0], [None], [], 1)
