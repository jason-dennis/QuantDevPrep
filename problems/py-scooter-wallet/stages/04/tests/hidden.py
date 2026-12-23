import random

from qdp_test import check_eq
from wallet import Wallets


def test_wrong_merges():
    w = Wallets()
    w.open(0, "a")
    check_eq(w.merge(1, "a", "a"), False)
    check_eq(w.merge(1, "a", "b"), False)
    check_eq(w.merge(1, "b", "a"), False)
    check_eq(w.balance_at(1, "a", 1), 0)
    check_eq(w.balance_at(1, "b", 1), None)


def test_money_comes_back_on_time():
    w = Wallets()
    w.open(0, "a")
    w.add(0, "a", 100)
    w.start_ride(10, "a", 60)
    check_eq(w.balance_at(500, "a", 69), 40)
    check_eq(w.balance_at(500, "a", 70), 100)
    w.start_ride(500, "a", 50)
    w.open(510, "b")
    w.merge(520, "b", "a")
    check_eq(w.balance_at(1000, "b", 559), 50)
    check_eq(w.balance_at(1000, "b", 560), 100)
    check_eq(w.balance_at(1000, "a", 560), None)


def test_a_new_account_with_an_old_name():
    w = Wallets()
    w.open(0, "a")
    w.open(0, "b")
    w.add(1, "b", 7)
    w.pay(2, "b", 3)
    w.merge(5, "a", "b")
    check_eq(w.top(5, 5), ["a(3)"])
    check_eq(w.open(5, "b"), True)
    w.add(8, "b", 1)
    check_eq([w.balance_at(9, "b", t) for t in (0, 1, 2, 4, 5, 7, 8)], [0, 7, 4, 4, 0, 0, 1])
    w.merge(9, "a", "b")
    check_eq([w.balance_at(9, "b", t) for t in (4, 8, 9)], [4, 1, None])
    check_eq(w.balance_at(9, "a", 9), 5)


def test_all_changes_are_in_the_past():
    rng = random.Random(5)
    w = Wallets()
    names = ["a", "b", "c"]
    seen = {name: {} for name in names}
    rides = []
    for time in range(600):
        name = rng.choice(names)
        action = rng.randrange(8)
        if action == 0:
            w.open(time, name)
        elif action < 4:
            w.add(time, name, rng.randrange(1, 50))
        elif action == 4:
            w.pay(time, name, rng.randrange(1, 40))
        elif action == 5:
            rides.append(w.start_ride(time, name, rng.randrange(1, 40)))
        elif action == 6 and rides:
            w.end_ride(time, name, rng.choice(rides), rng.randrange(20))
        elif rng.randrange(6) == 0:
            w.merge(time, name, rng.choice(names))
        for n in names:
            seen[n][time] = w.balance_at(time, n, time)
    for n in names:
        check_eq({t: w.balance_at(600, n, t) for t in range(600)}, seen[n])
