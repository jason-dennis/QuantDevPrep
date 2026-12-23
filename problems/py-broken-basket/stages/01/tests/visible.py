from basket import Basket
from qdp_test import check, check_eq


def test_example():
    a = Basket()
    a.add("tea", 250)
    a.add("tea", 240, 2)
    b = Basket()
    check_eq(b.items, {})
    check_eq(a.items, {"tea": [240, 3]})
    check_eq(a.count(), 3)
    check_eq(a.total(), 720)
    check_eq(a.total(10), 648)
    check_eq(b.total(), 0)


def test_remove_expensive():
    a = Basket()
    for name, price in (("a", 500), ("b", 100), ("c", 501), ("d", 900)):
        a.add(name, price)
    check_eq(a.remove_expensive(500), ["c", "d"])
    check_eq(list(a.items), ["a", "b"])
