from qdp_test import check_eq
from wallet import Wallets


def test_ranking():
    w = Wallets()
    check_eq(w.top(0, 3), [])
    for i, name in enumerate(["x", "b", "a", "B"]):
        w.open(0, name)
        w.add(0, name, 100)
        w.pay(0, name, 1 + i % 2 * 9)
    check_eq(w.top(1, 0), [])
    check_eq(w.top(1, 9), ["B(10)", "b(10)", "a(1)", "x(1)"])
