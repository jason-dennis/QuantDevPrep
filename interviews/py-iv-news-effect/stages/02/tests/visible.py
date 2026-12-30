import pandas as pd
from news import average_effect
from qdp_test import check_close, check_eq


def test_example():
    result = average_effect(pd.DataFrame({0: [0.01, 0.03], 1: [0.02, 0.0]}))
    check_eq(list(result.columns), ["mean", "error", "t", "total"])
    check_eq(list(result.index), [0, 1])
    check_close(result.loc[0, "error"], 0.01)
    check_close(result.loc[0, "t"], 2)
    check_close(result.loc[1, "total"], 0.03)
