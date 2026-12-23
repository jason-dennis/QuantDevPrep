from greenhouse import Greenhouse
from qdp_test import check_eq


def test_example():
    g = Greenhouse()
    check_eq(g.set(10, "roses", "light", "90", 5), None)
    check_eq(g.get(14, "roses", "light"), "90")
    check_eq(g.set(14, "roses", "light", "95", 5), "90")
    check_eq(g.get(18, "roses", "light"), "95")
    check_eq(g.get(19, "roses", "light"), None)
    check_eq(g.remove(19, "roses", "light"), False)
    check_eq(g.show(19, "roses"), [])
    check_eq(g.largest_rooms(19, 5), [])
