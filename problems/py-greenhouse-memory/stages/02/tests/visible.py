from greenhouse import Greenhouse
from qdp_test import check_eq


def test_example():
    g = Greenhouse()
    for room, key, value in (("tomatoes", "temperature", "24"), ("tomatoes", "tempo", "slow"), ("tomatoes", "light", "80"),
                             ("roses", "light", "60"), ("beans", "water", "3")):
        g.set(room, key, value)
    check_eq(g.show("tomatoes", "temp"), ["temperature=24", "tempo=slow"])
    check_eq(g.show("tomatoes"), ["light=80", "temperature=24", "tempo=slow"])
    check_eq(g.show("nobody"), [])
    check_eq(g.largest_rooms(2), ["tomatoes", "beans"])
