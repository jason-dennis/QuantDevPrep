from dice import value_of_limit
from qdp_test import check_close


def test_example():
    check_close(value_of_limit(6, 1), 20 / 6)
    check_close(value_of_limit(2, 3), 1)
    check_close(value_of_limit(6, 0), 0)
