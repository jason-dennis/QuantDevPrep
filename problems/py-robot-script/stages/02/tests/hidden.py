from qdp_test import check_eq, check_raises
from robot import TooManySteps, run


def test_jump_forwards_and_stop():
    check_eq(run("jump end\nsay 1\nmark end\nsay 2\nstop\nsay 3"), ["2"])
    check_eq(run("jump end\nsay 1\nmark end"), [])


def test_comparisons():
    for compare, expected in (("<", "100"), (">", "001"), ("==", "010"), ("!=", "101")):
        result = ""
        for a in (1, 2, 3):
            said = run(f"set a {a}\njumpif a {compare} 2 yes\nsay 0\nstop\nmark yes\nsay 1")
            result += said[0]
        check_eq(result, expected)


def test_names_and_steps():
    check_eq(run("set x 1\nmark x\nadd x 1\n\n# comment\njumpif x < 5 x\nsay x", 14), ["5"])
    check_raises(TooManySteps, run, "set x 1\nmark x\nadd x 1\njumpif x < 5 x\nsay x", 13)
    check_eq(run("", 0), [])
    check_raises(TooManySteps, run, "stop", 0)


def test_prime_numbers():
    script = """
    set n 2
    mark next
    set d 2
    mark try
    set square d
    mul square d
    jumpif square > n prime
    set m d            # find a multiple of d that is at least n
    mark more
    add m d
    jumpif m < n more
    jumpif m == n no
    add d 1
    jump try
    mark prime
    say n
    mark no
    add n 1
    jumpif n < 40 next
    """
    check_eq(run(script), [str(p) for p in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37)])


def test_a_million_steps():
    check_eq(run("set i 0\nmark a\nadd i 1\njumpif i < 300000 a\nsay i"), ["300000"])
