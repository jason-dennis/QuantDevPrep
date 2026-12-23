from greenhouse import Greenhouse
from qdp_test import check_eq


def test_example():
    g = Greenhouse()
    g.set(0, "roses", "light", "90", 10)
    g.set(0, "beans", "water", "3")
    check_eq(g.backup(4), 2)
    check_eq(g.set(5, "beans", "water", "0"), "3")
    check_eq(g.restore(100, 50), True)
    check_eq(g.get(100, "beans", "water"), "3")
    check_eq(g.get(105, "roses", "light"), "90")
    check_eq(g.get(106, "roses", "light"), None)
    check_eq(g.restore(107, 3), False)
