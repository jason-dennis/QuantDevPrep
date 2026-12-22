import numpy as np
import pandas as pd
from backtest import backtest
from qdp_test import check_close, check_frame


def test_compare_with_a_loop():
    rng = np.random.default_rng(3)
    prices = pd.Series(100 * np.exp(np.cumsum(rng.normal(0, 0.02, 150))))
    signal = pd.Series(rng.choice([-1.0, -0.5, 0.0, 0.5, 1.0], 150))
    rows = []
    position, equity = 0.0, 1.0
    for i in range(150):
        new = signal[i - 1] if i else 0.0
        gross = new * (prices[i] / prices[i - 1] - 1) if i else 0.0
        cost = abs(new - position) * 12.5 / 10_000
        equity *= 1 + gross - cost
        rows.append((new, gross, cost, gross - cost, equity))
        position = new
    check_frame(backtest(prices, signal, 12.5), pd.DataFrame(rows, columns=["position", "gross", "cost", "net", "equity"]))


def test_without_costs():
    prices = pd.Series([1.0, 2.0, 1.0])
    table = backtest(prices, pd.Series([1.0, 1.0, 1.0]), 0)
    check_close(table["equity"], [1, 2, 1])
    check_close(table["cost"], [0, 0, 0])
