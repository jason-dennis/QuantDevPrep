from qdp_test import check_eq
from train import Train


def test_example():
    train = Train(1, 4)
    check_eq(train.book("ana", 0, 3), 1)
    check_eq(train.wait("bob", 0, 3), None)
    check_eq(train.wait("cris", 0, 1), None)
    check_eq(train.wait("dan", 1, 2), None)
    check_eq(train.cancel("bob"), [])
    check_eq(train.cancel("ana"), ["cris", "dan"])
    check_eq(train.trip("dan"), [(1, 1, 2)])
    check_eq(train.trip("ana"), None)
