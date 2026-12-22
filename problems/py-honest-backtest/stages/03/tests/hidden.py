import numpy as np
import pandas as pd
from backtest import summary
from qdp_test import check_close, check_eq


def test_only_wins():
    result = summary(pd.Series([0.01, 0.02, 0.03]))
    check_close(result["max_drawdown"], 0.0)
    check_eq(result["longest_drawdown"], 0)


def test_nothing_happens():
    result = summary(pd.Series([0.0, 0.0, 0.0]))
    check_close(result, {"total_return": 0.0, "volatility": 0.0, "max_drawdown": 0.0, "longest_drawdown": 0})


def test_compare_with_a_loop():
    rng = np.random.default_rng(8)
    for _ in range(30):
        net = pd.Series(rng.normal(0, 0.03, 100))
        equity = peak = 1.0
        worst = longest = days = 0
        for r in net:
            equity *= 1 + r
            days += 1
            if equity >= peak:
                peak, days = equity, 0
            worst, longest = max(worst, 1 - equity / peak), max(longest, days)
        result = summary(net)
        check_close((result["total_return"], result["max_drawdown"]), (equity - 1, worst))
        check_eq((result["longest_drawdown"], type(result["longest_drawdown"])), (longest, int))
