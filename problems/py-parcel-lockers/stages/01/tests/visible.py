from lockers import ParcelStation
from qdp_test import check_eq


def test_example():
    s = ParcelStation({"B": 10, "A": 10, "C": 30})
    check_eq(s.store(1, "p1", 5), "A")
    check_eq(s.store(2, "p2", 10), "B")
    check_eq(s.store(3, "p3", 10), "C")
    check_eq(s.store(4, "p4", 1), None)
    check_eq(s.collect(5, "p1"), True)
    check_eq(s.collect(6, "p1"), False)
    check_eq(s.store(7, "p2", 5), None)
    check_eq(s.store(8, "p4", 11), None)
    check_eq(s.store(9, "p4", 10), "A")


def test_no_lockers():
    check_eq(ParcelStation({}).store(1, "p", 1), None)
