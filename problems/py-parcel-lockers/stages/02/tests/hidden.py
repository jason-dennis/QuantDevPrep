from lockers import ParcelStation
from qdp_test import check_eq


def test_only_stored_parcels_count():
    s = ParcelStation({"A": 10})
    s.store(1, "p", 10)
    s.store(1, "p", 10)
    s.store(1, "q", 10)
    s.collect(1, "p")
    s.collect(1, "p")
    s.store(1, "q", 11)
    check_eq(s.most_used(1), ["A(1)"])


def test_equal_numbers():
    s = ParcelStation({"c": 1, "a": 2, "b": 3})
    check_eq(s.most_used(2), ["a(0)", "b(0)"])
    check_eq(s.most_used(0), [])
    s.store(1, "p", 3)
    check_eq(s.most_used(3), ["b(1)", "a(0)", "c(0)"])


def test_numbers_are_not_compared_as_text():
    s = ParcelStation({"A": 1, "B": 2})
    for i in range(10):
        s.store(i, "p", 1)
        s.collect(i, "p")
    for i in range(9):
        s.store(i + 10, "p", 2)
        s.collect(i + 10, "p")
    check_eq(s.most_used(2), ["A(10)", "B(9)"])
