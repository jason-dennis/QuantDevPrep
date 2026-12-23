from qdp_test import check_eq
from wallet import Wallets


def test_example():
    w = Wallets()
    w.open(0, "ann")
    w.add(0, "ann", 1000)
    check_eq(w.start_ride(10, "ann", 600), "ride1")
    check_eq(w.pay(11, "ann", 500), None)
    check_eq(w.end_ride(30, "ann", "ride1", 250), 750)
    check_eq(w.start_ride(40, "ann", 700), "ride2")
    check_eq(w.pay(99, "ann", 100), None)
    check_eq(w.pay(100, "ann", 100), 650)
    check_eq(w.end_ride(100, "ann", "ride2", 5), None)
    check_eq(w.top(100, 1), ["ann(350)"])
