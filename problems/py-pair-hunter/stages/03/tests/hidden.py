import numpy as np
import pandas as pd
from pairs import fit_line, pair_profit, positions, z_scores
from qdp_test import check, check_close, check_eq


def test_borders():
    z = pd.Series([2.0, 0.5, -2.0, -0.5, -2.0, 2.0, -2.0])
    check_eq(list(positions(z, 2, 0.5)), [-1, 0, 1, 0, 1, -1, 1])
    check_eq(list(positions(pd.Series([1.0, 0.0, -1.0]), 1, 0)), [-1, 0, 1])
    check_eq(len(positions(pd.Series([], dtype=float), 2, 1)), 0)


def test_compare_with_a_diary():
    rng = np.random.default_rng(8)
    days = pd.date_range("2000-01-01", periods=400)
    x = pd.Series(100 + rng.normal(0, 1, 400).cumsum(), index=days)
    y = 5 + 1.7 * x + rng.normal(0, 2, 400)
    x.iloc[50] = np.nan
    table = pd.DataFrame({"x": x, "y": y}).dropna()
    signal = positions(z_scores(x, y, 20), 1.5, 0.3)
    expected, held, beta = [], 0, 0.0
    for i in range(len(table)):
        new = signal.iloc[i - 1] if i > 0 else 0
        if new != held:
            held = new
            if held:
                beta = fit_line(table["x"].iloc[i - 21:i - 1], table["y"].iloc[i - 21:i - 1])[1]
        if held:
            change = table.iloc[i] - table.iloc[i - 1]
            expected.append(held * (change["y"] - beta * change["x"]))
        else:
            expected.append(0.0)
    result = pair_profit(x, y, 20, 1.5, 0.3)
    check_eq(len(result), 399)
    check(np.count_nonzero(expected) > 50)
    check_close(result, expected, 1e-8)


def test_never_a_signal():
    days = pd.date_range("2000-01-01", periods=30)
    x = pd.Series(np.arange(30.0), index=days)
    check_close(pair_profit(x, x * 2, 5, 2, 1), [0.0] * 30)
