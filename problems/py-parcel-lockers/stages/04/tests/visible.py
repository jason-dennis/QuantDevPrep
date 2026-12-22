from lockers import ParcelStation
from qdp_test import check_eq


def test_example():
    s = ParcelStation({"A": 10, "B": 5})
    check_eq(s.store_or_wait(0, "p1", 10, 100), "A")
    check_eq(s.store_or_wait(1, "p2", 8, 30), None)
    check_eq(s.store_or_wait(2, "p3", 4), "B")
    check_eq(s.store_or_wait(3, "p4", 5, 10), None)
    check_eq(s.find(4, "p2"), "waiting")
    check_eq(s.collect(5, "p3"), True)
    check_eq(s.find(5, "p4"), "B")
    check_eq(s.find(120, "p2"), "A")
    check_eq(s.returned(130), ["p4", "p1", "p2"])


def test_cancel_and_too_large():
    s = ParcelStation({"A": 1})
    check_eq(s.store_or_wait(0, "big", 2), None)
    check_eq(s.find(0, "big"), "unknown")
    s.store(0, "p", 1)
    s.store_or_wait(0, "q", 1)
    check_eq(s.collect(1, "q"), False)
    check_eq(s.cancel(1, "q"), True)
    check_eq(s.cancel(1, "q"), False)
    s.collect(2, "p")
    check_eq(s.find(2, "q"), "unknown")
