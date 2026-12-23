import random

from greenhouse import Greenhouse
from qdp_test import check_eq


def test_replace_the_end():
    g = Greenhouse()
    g.set(0, "r", "k", "a", 2)
    g.set(1, "r", "k", "b")
    check_eq(g.get(1000, "r", "k"), "b")
    g.set(1000, "r", "k", "c", 1)
    check_eq(g.get(1000, "r", "k"), "c")
    check_eq(g.set(1001, "r", "k", "d"), None)
    check_eq(g.remove(1001, "r", "k"), True)


def test_compare_with_a_list():
    rng = random.Random(3)
    g = Greenhouse()
    history = {}
    time = 0
    for _ in range(4000):
        time += rng.randrange(3)
        there = {k: v for k, (v, end) in history.items() if time < end}
        room, key = rng.choice("ab"), rng.choice("xyz") * rng.randrange(1, 3)
        action = rng.randrange(5)
        if action < 2:
            lasts = rng.choice([None, 1, 5, 20])
            value = str(rng.randrange(100))
            check_eq(g.set(time, room, key, value, lasts), there.get((room, key)))
            history[room, key] = (value, float("inf") if lasts is None else time + lasts)
        elif action == 2:
            check_eq(g.remove(time, room, key), (room, key) in there)
            history.pop((room, key), None)
        elif action == 3:
            check_eq(g.show(time, room, key), [f"{k}={v}" for (r, k), v in sorted(there.items()) if r == room and k.startswith(key)])
        else:
            check_eq(g.get(time, room, key), there.get((room, key)))
            sizes = {r: sum(q == r for q, _ in there) for r in "ab"}
            check_eq(g.largest_rooms(time, 2), sorted((r for r in "ab" if sizes[r]), key=lambda r: (-sizes[r], r)))
