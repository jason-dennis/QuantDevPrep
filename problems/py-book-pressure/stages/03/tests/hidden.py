import numpy as np
import pandas as pd
from book import best_prices, pressure_report
from qdp_test import check, check_close, check_eq


def random_prices(seed, n):
    rng = np.random.default_rng(seed)
    table = pd.DataFrame({
        "time": pd.Timestamp("2026-03-02") + pd.to_timedelta(rng.integers(0, 4, n).cumsum(), unit="s"),
        "middle": rng.integers(90, 110, n) / 10, "pressure": rng.integers(-10, 11, n) / 10,
    }, index=rng.integers(0, 9, n))
    table.loc[rng.random(n) < 0.1, "middle"] = np.nan
    return table


def test_compare_with_a_loop():
    for seed in range(15):
        table = random_prices(seed, 100)
        for wait, groups in ((0, 1), (3, 4), (10, 5), (2, 20)):
            rows = [(t.time, t.middle, t.pressure) for t in table.itertuples() if t.middle == t.middle]
            rows = [r for i, r in enumerate(rows) if i + 1 == len(rows) or rows[i + 1][0] != r[0]]
            changes = [[] for _ in range(groups)]
            for time, middle, pressure in rows:
                later = time + pd.Timedelta(seconds=wait)
                if later > rows[-1][0]:
                    continue
                future = [m for t, m, _ in rows if t <= later][-1]
                tenths = round(pressure * 10) + 10
                changes[min(tenths * groups // 20, groups - 1)].append(future - middle)
            result = pressure_report(table, pd.Timedelta(seconds=wait), groups)
            check_eq(list(result["count"]), [len(c) for c in changes])
            check_close(list(result["mean_change"]), [float(np.mean(c)) if c else np.nan for c in changes])
            check_close(list(result["up"]), [sum(x > 0 for x in c) / len(c) if c else np.nan for c in changes])
            check_close(list(result["down"]), [sum(x < 0 for x in c) / len(c) if c else np.nan for c in changes])


def test_with_a_real_book():
    updates = pd.DataFrame({
        "time": pd.date_range("2026-03-02", periods=6, freq="1s"),
        "side": ["buy", "sell", "buy", "sell", "sell", "buy"],
        "price": [10.0, 10.2, 10.1, 10.2, 10.3, 10.2], "size": [900, 100, 100, 0, 100, 50],
    })
    result = pressure_report(best_prices(updates), pd.Timedelta("2s"))
    check_eq(int(result["count"].sum()), 2)
    check(result["count"].iloc[4] == 1)


def test_nothing_known():
    result = pressure_report(random_prices(1, 0), pd.Timedelta("1s"))
    check_eq(list(result["count"]), [0] * 5)


def test_many_rows():
    rng = np.random.default_rng(1)
    n = 500_000
    table = pd.DataFrame({"time": pd.date_range("2026-03-02", periods=n, freq="1ms"),
                          "middle": rng.normal(0, 1, n), "pressure": rng.uniform(-1, 1, n)})
    check_eq(int(pressure_report(table, pd.Timedelta("1s"))["count"].sum()), n - 1000)
