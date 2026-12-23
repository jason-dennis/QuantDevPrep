from greenhouse import Greenhouse
from qdp_test import check_eq


def test_empty_rooms_do_not_count():
    g = Greenhouse()
    g.set("a", "x", "1")
    g.set("b", "x", "1")
    g.remove("a", "x")
    check_eq(g.largest_rooms(10), ["b"])
    check_eq(g.largest_rooms(0), [])
    check_eq(g.show("a"), [])


def test_sorted_by_the_key():
    g = Greenhouse()
    # As complete texts, "a!=1" would come before "a=2", because "!" is smaller than "=".
    g.set("r", "a!", "1")
    g.set("r", "a", "2")
    g.set("r", "B", "3=3")
    check_eq(g.show("r"), ["B=3=3", "a=2", "a!=1"])
    check_eq(g.show("r", "a"), ["a=2", "a!=1"])
    check_eq(g.show("r", "a="), [])


def test_values_that_change():
    g = Greenhouse()
    for i in range(3):
        g.set("one", "k", str(i))
    g.set("two", "k", "")
    g.set("two", "l", "")
    check_eq(g.largest_rooms(5), ["two", "one"])
