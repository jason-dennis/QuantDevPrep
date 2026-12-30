from qdp_test import check_eq
from train import Train


def test_nobody_books_twice():
    train = Train(3, 4)
    check_eq(train.book("ana", 0, 1), 1)
    check_eq(train.book("ana", 2, 3), None)
    check_eq(train.book("bob", 2, 3), 1)
    check_eq(train.cancel("ana"), True)
    check_eq(train.cancel("ana"), False)
    check_eq(train.book("ana", 2, 3), 2)


def test_a_failed_booking_changes_nothing():
    train = Train(1, 5)
    check_eq(train.book("ana", 1, 2), 1)
    check_eq(train.book("bob", 0, 4), None)
    check_eq(train.cancel("bob"), False)
    check_eq(train.book("bob", 2, 4), 1)
    check_eq(train.book("cris", 0, 1), 1)
    check_eq(train.book("dan", 0, 1), None)


def test_full_train():
    train = Train(3, 2)
    check_eq([train.book(str(i), 0, 1) for i in range(5)], [1, 2, 3, None, None])
    train.cancel("1")
    check_eq(train.book("x", 0, 1), 2)
