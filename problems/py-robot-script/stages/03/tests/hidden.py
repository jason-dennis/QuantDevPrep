from qdp_test import check_eq, check_raises
from robot import ScriptError, TooManySteps, run


def wrong_line(program, *arguments):
    try:
        run(program, *arguments)
    except ScriptError as error:
        return error.line
    return None


def test_found_before_the_start():
    for line in ("hello", "SET x 1", "set x", "set x 1 2", "set 1x 1", "set -x 1", "set ä 1", "add 5 1", "set x 1.5",
                 "set x --1", "set x -", "set x +1", "set x ²", "say 1 2 a-b", "mark", "mark 1", "mark a b", "jump",
                 "jumpif 1 < 2", "jumpif 1 <= 2 m", "jumpif 1 < 2x m", "stop 1", "back 1", "call", "call m m"):
        check_eq(wrong_line(f"stop\nmark m\n{line}\n"), 3)
    check_eq(wrong_line("stop\nmark a\nmark b\nmark a"), 4)
    check_eq(wrong_line("stop\njump b\njump a\nmark a"), 2)
    check_eq(wrong_line("stop\njump b\nmark a\nmark a"), 4)
    check_eq(wrong_line("stop\njumpif 1 < 2 b"), 2)


def test_found_while_running():
    check_eq(wrong_line("say 1\nadd x 1"), 2)
    check_eq(wrong_line("set x x"), 1)
    check_eq(wrong_line("jumpif 1 == y a\nmark a"), 1)
    check_eq(wrong_line("stop\nsay x"), None)
    check_eq(wrong_line("call a\nback\nmark a\nback"), 2)


def test_calls_that_are_too_deep():
    script = "set n 0\ncall down\nsay n\nstop\nmark down\nadd n 1\njumpif n == 50 end\ncall down\nmark end\nback"
    check_eq(run(script, 1_000_000, 50), ["50"])
    check_eq(wrong_line(script, 1_000_000, 49), 8)
    check_raises(TooManySteps, run, script, 20)
    # Many calls after each other are no problem.
    check_eq(run("set i 0\nmark a\ncall f\njumpif i < 5000 a\nsay i\nstop\nmark f\nadd i 1\nback", 100_000, 1), ["5000"])


def test_steps_come_first():
    check_raises(TooManySteps, run, "say 1\nback", 1)
    check_eq(wrong_line("say 1\nback", 2), 2)


def test_a_script_that_calls_itself():
    script = """
    set n 6
    set result 1
    call factorial
    say result
    stop
    mark factorial
    jumpif n < 2 done
    mul result n
    sub n 1
    call factorial
    mark done
    back
    """
    check_eq(run(script), ["720"])
