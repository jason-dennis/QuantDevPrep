from basket import Basket
from qdp_test import check, check_eq


def test_notes_are_not_shared():
    a, b = Basket(), Basket()
    a.notes.append("fragile")
    check_eq(b.notes, [])
    check_eq(Basket().notes, [])
    mine = ["x"]
    c = Basket(mine)
    c.notes.append("y")
    check_eq(mine, ["x"])


def test_every_percentage():
    for price in (1, 99, 1130, 1999, 333_333):
        a = Basket()
        a.add("x", price)
        for percent in range(101):
            total = a.total(percent)
            check_eq(total, price * (100 - percent) // 100)
            check(type(total) is int)


def test_merge():
    a, b = Basket(["one"]), Basket(["two"])
    a.add("tea", 100, 2)
    b.add("milk", 90)
    b.add("tea", 110, 3)
    a.merge(b)
    check_eq(a.items, {"tea": [110, 5], "milk": [90, 1]})
    check_eq(list(a.items), ["tea", "milk"])
    check_eq(a.notes, ["one", "two"])
    a.add("milk", 80)
    a.items["tea"][1] = 77
    check_eq(b.items, {"milk": [90, 1], "tea": [110, 3]})
    check_eq(b.notes, ["two"])


def test_merge_with_itself():
    a = Basket(["n"])
    a.add("tea", 100, 2)
    a.merge(a)
    check_eq(a.items, {"tea": [100, 4]})
    check_eq(a.notes, ["n", "n"])


def test_free_items():
    a = Basket()
    a.add("sample", 0)
    check_eq(a.total(), 0)
    check_eq(a.total(50), 0)
    check_eq(a.count(), 1)
    check_eq(a.remove_expensive(-1), ["sample"])
    check_eq(a.remove_expensive(0), [])
