import numpy as np
import pandas as pd
from luck import luck_probability
from qdp_test import check, check_close, check_eq


def test_one_good_strategy():
    rng = np.random.default_rng(1)
    returns = pd.DataFrame(rng.normal(0, 1, (500, 50)), columns=[f"s{i}" for i in range(50)])
    returns["s7"] += 0.25
    result = luck_probability(returns, samples=500)
    check_eq(list(result.index), list(returns.columns))
    check(result["s7"] < 0.01)
    check(result.drop("s7").min() > 0.05)


def test_smallest_result():
    returns = pd.DataFrame({"a": [1.0, 1.1, 0.9, 1.0] * 20})
    check_close(luck_probability(returns, samples=99)["a"], 0.01)
