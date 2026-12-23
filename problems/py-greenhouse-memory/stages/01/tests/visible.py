from greenhouse import Greenhouse
from qdp_test import check_eq


def test_example():
    g = Greenhouse()
    check_eq(g.set("tomatoes", "temperature", "22"), None)
    check_eq(g.set("tomatoes", "temperature", "24"), "22")
    check_eq(g.get("tomatoes", "temperature"), "24")
    check_eq(g.get("roses", "temperature"), None)
    check_eq(g.remove("tomatoes", "temperature"), True)
    check_eq(g.remove("tomatoes", "temperature"), False)
