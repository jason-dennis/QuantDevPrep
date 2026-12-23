import numpy as np
import pandas as pd
from pairs import fit_line, z_scores
from qdp_test import check, check_close, check_eq


def prices(seed, n):
    rng = np.random.default_rng(seed)
    days = pd.date_range("2000-01-01", periods=n)
    x = pd.Series(100 + rng.normal(0, 1, n).cumsum(), index=days)
    return x, 5 + 1.7 * x + rng.normal(0, 2, n)


def test_compare_with_a_loop():
    x, y = prices(3, 80)
    x.iloc[[5, 6, 40]] = np.nan
    y = y.drop(y.index[[10, 41]]).sample(frac=1, random_state=2)
    table = pd.DataFrame({"x": x, "y": y}).dropna().sort_index()
    expected = []
    for i in range(len(table)):
        before = table.iloc[max(0, i - 10):i]
        if len(before) < 10:
            expected.append(np.nan)
            continue
        alpha, beta = fit_line(before["x"], before["y"])
        errors = before["y"] - alpha - beta * before["x"]
        today = table.iloc[i]
        expected.append((today["y"] - alpha - beta * today["x"]) / np.sqrt((errors**2).sum() / 8))
    result = z_scores(x, y, 10)
    check_eq(list(result.index), list(table.index))
    check_close(result, expected, 1e-6)


def test_no_look_into_the_future():
    x, y = prices(4, 100)
    before = z_scores(x, y, 20)
    y2 = y.copy()
    y2.iloc[60] += 50
    after = z_scores(x, y2, 20)
    check_close(after.iloc[:60], before.iloc[:60])
    check(abs(after.iloc[60]) > abs(before.iloc[60]))


def test_perfect_lines_with_rounding_errors():
    days = pd.date_range("2000-01-01", periods=60)
    x = pd.Series(np.random.default_rng(6).normal(10, 1, 60).round(1), index=days)
    check(z_scores(x, 2.1 * x + 0.7, 7).isna().all())
    check(z_scores(x, 0.1 * x - 0.3, 4).isna().all())


def test_short_and_long():
    x, y = prices(5, 20_000)
    check_eq(int(z_scores(x, y, 100).notna().sum()), 19_900)
    check(z_scores(x.iloc[:5], y.iloc[:5], 5).isna().all())
    check_eq(len(z_scores(x.iloc[:0], y.iloc[:0], 5)), 0)
