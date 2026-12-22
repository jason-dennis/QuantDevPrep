import math

import numpy as np
import pandas as pd
from price_table import find_spikes, remove_spikes
from qdp_test import check, check_eq, check_frame


def test_compare_with_a_loop():
    rng = np.random.default_rng(9)
    values = 100 * np.exp(np.cumsum(rng.normal(0, 0.05, (120, 5)), axis=0))
    values *= np.where(rng.random((120, 5)) < 0.15, rng.choice([0.1, 10.0], (120, 5)), 1.0)
    values[rng.random((120, 5)) < 0.2] = math.nan
    table = pd.DataFrame(values, index=pd.bdate_range("2026-01-01", periods=120), columns=list("ABCDE"))
    expected = np.zeros(values.shape, dtype=bool)
    for c in range(5):
        known = [r for r in range(120) if not math.isnan(values[r, c])]
        for before, now, after in zip(known, known[1:], known[2:]):
            x, y, z = values[before, c], values[now, c], values[after, c]
            expected[now, c] = abs(y / x - 1) > 0.4 and abs(y / z - 1) > 0.4 and abs(z / x - 1) <= 0.4
    check(expected.sum() > 20)
    spikes = find_spikes(table, 0.4)
    check_eq(spikes.to_numpy().astype(bool).tolist(), expected.tolist())
    cleaned, count = remove_spikes(table, 0.4)
    check_eq((count, type(count)), (int(expected.sum()), int))
    check_frame(cleaned, table.where(~expected))


def test_first_and_last_price():
    table = pd.DataFrame({"A": [1000.0, 100, 101, 1], "B": [math.nan, 5, math.nan, math.nan]},
                         index=pd.bdate_range("2026-03-02", periods=4))
    check_eq(remove_spikes(table, 0.5)[1], 0)


def test_large_table():
    rng = np.random.default_rng(1)
    table = pd.DataFrame(100 * np.exp(np.cumsum(rng.normal(0, 0.01, (5_000, 500)), axis=0)),
                         index=pd.bdate_range("2000-01-03", periods=5_000))
    table.iloc[100, 7] *= 10
    check_eq(remove_spikes(table, 0.5)[1], 1)
