from qdp_test import check_eq
from robot import run


def test_example():
    check_eq(run("set x 5\nset y x      # y is 5 now\nmul x -3\nadd y 1\nsay x y 7\n"), ["-15 6 7"])


def test_empty_lines():
    check_eq(run("\n   \n# nothing\n  say   1   2  \nsay\n"), ["1 2", ""])
