import pandas as pd
from qdp_test import check, check_close, check_eq
from risk import is_possible, repair

NAMES = list("ABC")
WRONG = pd.DataFrame([[1, 0.9, -0.9], [0.9, 1, 0.9], [-0.9, 0.9, 1]], index=NAMES, columns=NAMES)


def test_example():
    check(not is_possible(WRONG))
    result = repair(WRONG)
    check_close(result.to_numpy(), [[1, 0.5, -0.5], [0.5, 1, 0.5], [-0.5, 0.5, 1]])
    check(is_possible(result))
    check_eq(list(result.index), NAMES)


def test_not_symmetric():
    check(not is_possible(pd.DataFrame([[1.0, 0.5], [0.4, 1.0]])))
    check(is_possible(pd.DataFrame([[1.0, 0.5], [0.5, 1.0]])))
