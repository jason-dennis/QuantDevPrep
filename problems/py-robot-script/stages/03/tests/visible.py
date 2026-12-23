from qdp_test import check_eq
from robot import ScriptError, TooManySteps, run


def wrong_line(program, *arguments):
    try:
        run(program, *arguments)
    except ScriptError as error:
        return error.line
    return None


def test_call():
    check_eq(run("set x 3\ncall double\ncall double\nsay x\nstop\nmark double\nmul x 2\nback"), ["12"])


def test_mistakes():
    check_eq(wrong_line("say 1\n\nad x 5"), 3)
    check_eq(wrong_line("set x 1\nsay y"), 2)
    check_eq(wrong_line("back"), 1)
    check_eq(wrong_line("jump nowhere\nset x"), 2)
    check_eq(wrong_line("mark a\ncall a"), 2)
