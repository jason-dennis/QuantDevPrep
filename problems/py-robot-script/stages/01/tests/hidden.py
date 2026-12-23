from qdp_test import check_eq
from robot import run


def test_same_name_twice():
    check_eq(run("set a_1 4\nadd a_1 a_1\nmul a_1 a_1\nsub a_1 a_1\nsay a_1"), ["0"])
    check_eq(run("set set 3\nset say set\nsay say set"), ["3 3"])


def test_large_numbers():
    check_eq(run("set x 2\n" + "mul x x\n" * 8 + "say x -0 007"), [f"{2**256} 0 7"])


def test_comments_everywhere():
    check_eq(run("set x 1#2\nsay x#\n#say x\nsay x # x"), ["1", "1"])
    check_eq(run(""), [])
