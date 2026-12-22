import pandas as pd
from backtest import backtest, strategy_returns
from qdp_test import check_close, check_frame

INDEX = pd.bdate_range("2026-03-02", periods=4)
PRICES = pd.Series([100.0, 110.0, 110.0, 99.0], index=INDEX)
SIGNAL = pd.Series([1.0, 1.0, -1.0, 0.0], index=INDEX)


def test_example():
    check_frame(backtest(PRICES, SIGNAL, 100), pd.DataFrame({
        "position": [0, 1, 1, -1], "gross": [0, 0.1, 0, 0.1], "cost": [0, 0.01, 0, 0.02],
        "net": [0, 0.09, 0, 0.08], "equity": [1, 1.09, 1.09, 1.1772],
    }, index=INDEX))


def test_returns_still_work():
    check_close(strategy_returns(PRICES, SIGNAL), [0, 0.1, 0, 0.1])
