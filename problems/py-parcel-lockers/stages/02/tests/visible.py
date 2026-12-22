from lockers import ParcelStation
from qdp_test import check_eq


def test_example():
    s = ParcelStation({"A": 10, "B": 20, "C": 20})
    check_eq(s.store(1, "p1", 15), "B")
    check_eq(s.collect(2, "p1"), True)
    check_eq(s.store(3, "p2", 15), "B")
    check_eq(s.store(4, "p3", 10), "A")
    check_eq(s.most_used(2), ["B(2)", "A(1)"])
    check_eq(s.most_used(9), ["B(2)", "A(1)", "C(0)"])
