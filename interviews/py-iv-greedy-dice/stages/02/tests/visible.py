from dice import best_turn
from qdp_test import check_close, check_eq


def test_example():
    limit, value = best_turn(6)
    check_eq(limit, 20)
    check_close(value, 8.141798, 1e-5)
    check_eq(best_turn(2), (2, 1.0))
    check_eq(best_turn(6, 2)[0], 9)
