from qdp_test import check_eq
from wallet import Wallets


def test_down_to_zero():
    w = Wallets()
    w.open(0, "a")
    w.open(0, "b")
    check_eq(w.pay(0, "a", 1), None)
    w.add(0, "a", 5)
    check_eq(w.pay(0, "a", 5), 0)
    check_eq(w.open(1, "a"), False)
    check_eq(w.add(1, "b", 7), 7)
    check_eq(w.add(1, "a", 1), 1)
