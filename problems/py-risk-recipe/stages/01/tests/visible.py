import math

import pandas as pd
from qdp_test import check_close, check_eq, check_raises
from risk import covariance


def test_example():
    returns = pd.DataFrame({"A": [1, math.nan, 3, 3], "B": [2, 5, 2, 8]})
    result = covariance(returns, 1)
    check_eq(list(result.columns), ["A", "B"])
    check_eq(list(result.index), ["A", "B"])
    check_close(result.to_numpy(), [[24 / 49, 48 / 49], [48 / 49, 432 / 49]])


def test_errors():
    returns = pd.DataFrame({"A": [1.0, 2.0, math.nan]})
    check_raises(ValueError, covariance, returns, 0)
    check_raises(ValueError, covariance, returns.iloc[1:], 5)
