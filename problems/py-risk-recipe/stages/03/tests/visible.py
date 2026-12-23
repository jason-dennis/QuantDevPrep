import math

import pandas as pd
from qdp_test import check_close, check_eq, check_raises
from risk import risk_shares, safest_mix, volatility

MATRIX = pd.DataFrame([[0.04, 0], [0, 0.01]], index=["A", "B"], columns=["A", "B"])


def test_example():
    mix = safest_mix(MATRIX)
    check_close(dict(mix), {"A": 0.2, "B": 0.8})
    check_close(volatility(mix, MATRIX), math.sqrt(0.008))
    check_close(dict(risk_shares(pd.Series({"B": 0.5, "A": 0.5}), MATRIX)), {"A": 0.8, "B": 0.2})


def test_names():
    check_close(volatility(pd.Series({"B": 0.0, "A": 1.0}), MATRIX), 0.2)
    check_raises(ValueError, volatility, pd.Series({"A": 1.0}), MATRIX)
    check_raises(ValueError, risk_shares, pd.Series({"A": 1.0, "C": 1.0}), MATRIX)
