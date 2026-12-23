from qdp_test import check_eq
from wallet import Wallets


def test_example():
    w = Wallets()
    check_eq(w.open(1, "ann"), True)
    check_eq(w.open(2, "ann"), False)
    check_eq(w.add(3, "ann", 500), 500)
    check_eq(w.pay(4, "ann", 200), 300)
    check_eq(w.pay(5, "ann", 301), None)
    check_eq(w.pay(6, "bob", 1), None)
    check_eq(w.add(6, "bob", 1), None)
