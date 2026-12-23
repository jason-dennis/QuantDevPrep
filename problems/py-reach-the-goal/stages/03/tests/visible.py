from goal import best_plan
from qdp_test import check_close, check_eq


def test_one_round():
    chances, bets = best_plan(10, 0.4, 1)
    check_close(chances, [0, 0, 0, 0, 0, 0.4, 0.4, 0.4, 0.4, 0.4, 1])
    check_eq(bets, [0, 0, 0, 0, 0, 5, 4, 3, 2, 1, 0])


def test_two_rounds():
    chances, bets = best_plan(4, 0.4, 2)
    check_close(chances, [0, 0.16, 0.4, 0.64, 1])
    check_eq(bets, [0, 1, 0, 1, 0])
