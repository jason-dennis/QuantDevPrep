from greenhouse import Greenhouse
from qdp_test import check_eq


def test_the_same_backup_many_times():
    g = Greenhouse()
    g.set(0, "r", "a", "1")
    g.set(0, "r", "b", "1", 5)
    g.backup(1)
    for time in (10, 20, 30):
        check_eq(g.restore(time, 1), True)
        check_eq(g.show(time, "r"), ["a=1", "b=1"])
        check_eq(g.show(time + 4, "r"), ["a=1"])
        g.set(time + 4, "r", "a", "changed")
        g.set(time + 4, "r", "b", "changed")
        g.set(time + 4, "new", "x", "1")
    g.restore(40, 40)
    check_eq(g.largest_rooms(40, 9), ["r"])


def test_which_backup():
    g = Greenhouse()
    for time, value in ((1, "a"), (5, "b"), (5, "c"), (9, "d")):
        g.set(time, "r", "k", value)
        g.backup(time)
    for backup_time, value in ((1, "a"), (4, "a"), (5, "c"), (8, "c"), (9, "d"), (99, "d")):
        check_eq(g.restore(10, backup_time), True)
        check_eq(g.get(10, "r", "k"), value)
    check_eq(g.restore(10, 0), False)
    check_eq(g.get(10, "r", "k"), "d")


def test_what_is_gone_is_not_saved():
    g = Greenhouse()
    check_eq(g.backup(0), 0)
    g.set(1, "r", "k", "v", 3)
    check_eq(g.backup(4), 0)
    g.set(5, "r", "k", "v")
    g.remove(5, "r", "k")
    check_eq(g.backup(5), 0)
    g.set(6, "r", "k", "w")
    check_eq(g.restore(7, 4), True)
    check_eq(g.get(7, "r", "k"), None)


def test_backup_of_a_restored_state():
    g = Greenhouse()
    g.set(0, "r", "k", "v", 10)
    g.backup(4)
    g.restore(100, 4)
    g.backup(103)
    g.restore(200, 103)
    check_eq(g.get(202, "r", "k"), "v")
    check_eq(g.get(203, "r", "k"), None)
