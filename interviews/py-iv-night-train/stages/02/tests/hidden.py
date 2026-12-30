from qdp_test import check_eq
from train import Train


def test_the_longest_free_seat():
    train = Train(3, 8)
    for name, start in (("a", 0), ("b", 0), ("c", 4)):
        train.book(name, start, 7)
    train.cancel("a")
    train.cancel("b")
    check_eq(train.book("d", 2, 7), 1)
    check_eq(train.book("e", 0, 3), 2)
    check_eq(train.book_with_changes("x", 0, 7), [(3, 0, 4), (2, 4, 7)])


def test_without_a_change():
    train = Train(2, 5)
    check_eq(train.book_with_changes("a", 1, 3), [(1, 1, 3)])
    check_eq(train.book_with_changes("a", 3, 4), None)
    check_eq(train.book_with_changes("b", 0, 4), [(2, 0, 4)])
    check_eq(train.book("c", 0, 1), 1)


def test_cancel_a_long_trip():
    train = Train(2, 5)
    train.book("a", 0, 1)
    train.book("b", 2, 4)
    check_eq(train.book("c", 3, 4), 2)
    check_eq(train.book_with_changes("x", 0, 3), [(2, 0, 3)])
    check_eq(train.book_with_changes("y", 0, 2), None)
    check_eq(train.cancel("c"), True)
    check_eq(train.cancel("x"), True)
    train.book("d", 1, 2)
    check_eq(train.book_with_changes("y", 0, 4), [(2, 0, 4)])


def test_nothing_changes_without_a_trip():
    train = Train(2, 5)
    train.book("a", 2, 3)
    train.book("b", 2, 3)
    check_eq(train.book_with_changes("x", 0, 4), None)
    check_eq(train.cancel("x"), False)
    check_eq(train.book("c", 0, 2), 1)
    check_eq(train.book("d", 3, 4), 1)


def test_ties():
    train = Train(4, 4)
    train.book("a", 0, 1)
    train.book("b", 0, 1)
    check_eq(train.book_with_changes("x", 0, 3), [(3, 0, 3)])
    check_eq(train.book_with_changes("y", 1, 3), [(1, 1, 3)])
