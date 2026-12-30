from qdp_test import check_eq
from train import Train


def test_example():
    train = Train(2, 6)
    check_eq(train.book("ana", 0, 5), 1)
    check_eq(train.book("bob", 3, 5), 2)
    check_eq(train.cancel("ana"), True)
    check_eq(train.book("eva", 0, 2), 1)
    check_eq(train.book("cris", 0, 5), None)
    check_eq(train.book_with_changes("cris", 0, 5), [(2, 0, 3), (1, 3, 5)])
    check_eq(train.book_with_changes("dan", 0, 5), None)
