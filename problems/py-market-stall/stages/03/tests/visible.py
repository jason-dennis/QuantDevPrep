import numpy as np
from qdp_test import check, check_close, check_eq
from stall import compare_rules


def test_example():
    result = compare_rules([(0.2, 0.0, 1000), (0.2, 0.02, 1000)])
    check_eq(list(result.columns), ["margin", "lean", "limit", "mean", "deviation", "loss", "largest_stock"])
    check_eq(list(result["lean"]), [0.0, 0.02])
    first, second = result.iloc[0], result.iloc[1]
    check_close(first["mean"], 400 * 0.5 * np.exp(-1) * 0.2, 1.0)
    check(second["deviation"] < 0.7 * first["deviation"])
    check(second["largest_stock"] < 0.8 * first["largest_stock"])


def test_the_same_days_for_all():
    result = compare_rules([(0.1, 0.01, 5), (0.3, 0, 5), (0.1, 0.01, 5)], days=50, steps=30, seed=4)
    check_eq(list(result.iloc[0]), list(result.iloc[2]))
