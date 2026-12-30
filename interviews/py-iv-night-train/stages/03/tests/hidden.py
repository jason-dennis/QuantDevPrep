from qdp_test import check_eq
from train import Train


def test_the_first_one_wins():
    train = Train(1, 4)
    train.book("a", 0, 3)
    train.wait("b", 1, 3)
    train.wait("c", 2, 3)
    train.wait("d", 0, 1)
    check_eq(train.cancel("a"), ["b", "d"])
    check_eq(train.trip("c"), None)
    check_eq(train.cancel("d"), [])
    check_eq(train.cancel("b"), ["c"])
    check_eq(train.trip("c"), [(1, 2, 3)])


def test_nobody_twice():
    train = Train(1, 3)
    check_eq(train.wait("a", 0, 2), [(1, 0, 2)])
    check_eq(train.wait("b", 0, 1), None)
    check_eq(train.book("b", 0, 1), None)
    check_eq(train.wait("b", 1, 2), None)
    check_eq(train.cancel("nobody"), None)
    check_eq(train.cancel("a"), ["b"])
    check_eq(train.trip("b"), [(1, 0, 1)])
    check_eq(train.wait("b", 1, 2), None)
    check_eq(train.cancel("b"), [])
    check_eq(train.cancel("b"), None)


def test_with_changes_from_the_list():
    train = Train(2, 4)
    train.book("a", 0, 1)
    train.book("b", 0, 2)
    train.book("c", 2, 3)
    check_eq(train.trip("c"), [(1, 2, 3)])
    check_eq(train.wait("x", 0, 3), None)
    check_eq(train.cancel("a"), ["x"])
    check_eq(train.trip("x"), [(1, 0, 2), (2, 2, 3)])


def test_whoever_cancels_the_waiting_can_come_back():
    train = Train(1, 2)
    train.book("a", 0, 1)
    train.wait("b", 0, 1)
    train.wait("c", 0, 1)
    train.cancel("b")
    train.wait("b", 0, 1)
    check_eq(train.cancel("a"), ["c"])
    check_eq(train.cancel("c"), ["b"])


def test_nobody_can_change_our_list():
    train = Train(1, 3)
    train.wait("a", 0, 2)
    train.trip("a").clear()
    check_eq(train.trip("a"), [(1, 0, 2)])
    train.wait("b", 0, 1)
    train.wait("a", 0, 1)
    check_eq(train.cancel("a"), ["b"])
