from qdp_test import check_eq
from wallet import Wallets


def test_example():
    w = Wallets()
    for name in ("cat", "bob", "ann"):
        w.open(1, name)
        w.add(1, name, 1000)
    w.pay(2, "ann", 200)
    w.pay(3, "cat", 300)
    w.pay(4, "ann", 100)
    w.pay(5, "bob", 5000)
    check_eq(w.top(9, 2), ["ann(300)", "cat(300)"])
    check_eq(w.top(9, 5), ["ann(300)", "cat(300)", "bob(0)"])
