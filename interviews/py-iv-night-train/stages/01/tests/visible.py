from qdp_test import check_eq
from train import Train


def test_example():
    train = Train(2, 6)
    check_eq(train.book("ana", 0, 3), 1)
    check_eq(train.book("bob", 2, 5), 2)
    check_eq(train.book("cris", 3, 5), 1)
    check_eq(train.book("dan", 1, 4), None)
    check_eq(train.cancel("bob"), True)
    check_eq(train.book("dan", 1, 4), 2)
