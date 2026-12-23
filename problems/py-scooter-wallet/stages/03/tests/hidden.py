from qdp_test import check_eq
from wallet import Wallets


def test_wrong_calls():
    w = Wallets()
    for name in ("a", "b"):
        w.open(0, name)
        w.add(0, name, 100)
    check_eq(w.start_ride(0, "c", 1), None)
    check_eq(w.start_ride(0, "a", 101), None)
    check_eq(w.start_ride(0, "a", 100), "ride1")
    check_eq(w.end_ride(1, "b", "ride1", 0), None)
    check_eq(w.end_ride(1, "a", "ride1", 101), None)
    check_eq(w.end_ride(1, "a", "ride2", 0), None)
    check_eq(w.end_ride(1, "a", "ride1", 100), 0)
    check_eq(w.end_ride(1, "a", "ride1", 0), None)
    check_eq(w.start_ride(2, "b", 1), "ride2")
    check_eq(w.top(3, 2), ["a(100)", "b(0)"])


def test_several_rides_at_once():
    w = Wallets()
    w.open(0, "a")
    w.add(0, "a", 100)
    for time, amount in ((0, 10), (5, 20), (5, 30), (20, 40)):
        w.start_ride(time, "a", amount)
    check_eq(w.end_ride(6, "a", "ride2", 5), 15)
    check_eq(w.add(59, "a", 1), 16)
    check_eq(w.add(60, "a", 1), 27)
    check_eq(w.add(70, "a", 1), 58)
    check_eq(w.end_ride(79, "a", "ride4", 40), 58)
    check_eq(w.top(500, 1), ["a(45)"])


def test_many_rides():
    w = Wallets()
    w.open(0, "a")
    w.add(0, "a", 200_000)
    for i in range(100_000):
        check_eq(w.start_ride(i // 2000, "a", 1), f"ride{i + 1}")
    check_eq(w.add(1000, "a", 1), 200_001)
