from greenhouse import Greenhouse
from qdp_test import check_eq


def test_rooms_are_independent():
    g = Greenhouse()
    g.set("a", "x", "1")
    g.set("b", "x", "2")
    check_eq(g.remove("a", "x"), True)
    check_eq(g.get("a", "x"), None)
    check_eq(g.get("b", "x"), "2")
    check_eq(g.remove("c", "x"), False)


def test_empty_texts():
    g = Greenhouse()
    check_eq(g.set("", "", ""), None)
    check_eq(g.get("", ""), "")
    check_eq(g.set("", "", "x"), "")
    g.set("", "", "")
    check_eq(g.remove("", ""), True)


def test_two_databases():
    a, b = Greenhouse(), Greenhouse()
    a.set("r", "k", "v")
    check_eq(b.get("r", "k"), None)
