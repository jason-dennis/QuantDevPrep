import numpy as np
from qdp_test import check, check_close, check_eq, check_raises
from stall import compare_rules


def test_nothing_happens():
    result = compare_rules([(0.2, 0, 0), (0.2, 0, 10)], days=100, steps=20, chance=0.0)
    check_close(result[["mean", "deviation", "loss", "largest_stock"]].to_numpy(), [[0.0] * 4] * 2)


def test_price_without_moves():
    # Everybody comes, and each trade wins exactly the margin.
    margin = 0.1
    result = compare_rules([(margin, 0, 10_000)], days=4000, steps=100, move=0.0, chance=1.0, patience=0.1).iloc[0]
    p = np.exp(-1)
    check_close(result["mean"], 200 * p * margin, 0.05)
    check_close(result["deviation"], np.sqrt(200 * p * (1 - p)) * margin, 0.03)
    check_eq(float(result["loss"]), 0.0)


def test_the_last_change_counts():
    # One step: the stock is 1, 0 or -1, and then the price moves once.
    result = compare_rules([(1e-9, 0, 10)], days=40_000, steps=1, move=1.0, chance=0.5, patience=0.1).iloc[0]
    check_close(result["deviation"], np.sqrt(0.5), 0.02)
    check_close(result["largest_stock"], 0.5, 0.02)
    check_close(result["loss"], 0.25, 0.02)


def test_limit_and_seed():
    rules = [(0.05, 0, 1), (0.05, 0, 3), (0.05, 0, 1000)]
    a = compare_rules(rules, days=300, seed=1)
    check(a["largest_stock"].iloc[0] <= 1 and a["largest_stock"].iloc[1] <= 3 < a["largest_stock"].iloc[2])
    check(a.equals(compare_rules(rules, days=300, seed=1)))
    check(not a.equals(compare_rules(rules, days=300, seed=2)))


def test_errors_and_speed():
    check_raises(ValueError, compare_rules, [(1, 0, 1)], 1)
    check_raises(ValueError, compare_rules, [(1, 0, 1)], 5, 0)
    check_eq(len(compare_rules([(0.1 * i, 0.01, 10) for i in range(1, 6)])), 5)
