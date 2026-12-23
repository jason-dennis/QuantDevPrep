from qdp_test import check_eq, check_raises
from robot import TooManySteps, run

LOOP = "set n 3\nmark again\nsay n\nsub n 1\njumpif n > 0 again\nsay 100"


def test_example():
    check_eq(run(LOOP), ["3", "2", "1", "100"])
    check_eq(run(LOOP, 14), ["3", "2", "1", "100"])
    check_raises(TooManySteps, run, LOOP, 13)


def test_endless():
    check_raises(TooManySteps, run, "mark a\njump a")
