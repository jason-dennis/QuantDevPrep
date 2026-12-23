from qdp_test import check_eq
from wallet import Wallets


def test_example():
    w = Wallets()
    w.open(0, "ann")
    w.add(5, "ann", 100)
    w.open(5, "bob")
    w.add(5, "bob", 40)
    check_eq(w.merge(10, "ann", "bob"), True)
    check_eq(w.balance_at(20, "ann", 9), 100)
    check_eq(w.balance_at(20, "ann", 10), 140)
    check_eq(w.balance_at(20, "bob", 4), None)
    check_eq(w.balance_at(20, "bob", 9), 40)
    check_eq(w.balance_at(20, "bob", 10), None)
    check_eq(w.pay(20, "bob", 1), None)


def test_rides_move_too():
    w = Wallets()
    for name in ("a", "b"):
        w.open(0, name)
        w.add(0, name, 100)
    ride = w.start_ride(1, "b", 30)
    w.merge(2, "a", "b")
    check_eq(w.end_ride(3, "b", ride, 10), None)
    check_eq(w.end_ride(3, "a", ride, 10), 190)
    check_eq(w.top(3, 5), ["a(10)"])
