from lockers import ParcelStation
from qdp_test import check_eq


def test_example():
    s = ParcelStation({"A": 10})
    check_eq(s.store(0, "p1", 5, 100), "A")
    check_eq(s.store(99, "p2", 5), None)
    check_eq(s.store(100, "p2", 5, 50), "A")
    check_eq(s.collect(100, "p1"), False)
    check_eq(s.collect(149, "p2"), True)
    check_eq(s.returned(1000), ["p1"])
    check_eq(s.most_used(1000, 1), ["A(2)"])


def test_order_at_the_same_moment():
    s = ParcelStation({"A": 1, "B": 1, "C": 1})
    s.store(0, "z", 1, 10)
    s.store(5, "a", 1, 5)
    s.store(6, "m", 1, 1)
    check_eq(s.returned(10), ["m", "z", "a"])
