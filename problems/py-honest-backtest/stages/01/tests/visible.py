import pandas as pd
from backtest import crossover_signal, strategy_returns
from qdp_test import check_close, check_raises

PRICES = pd.Series([10.0, 11.0, 12.0, 9.0, 9.0], index=pd.bdate_range("2026-03-02", periods=5))


def test_example():
    signal = crossover_signal(PRICES, 1, 2)
    check_close(signal, [0, 1, 1, 0, 0])
    check_close(strategy_returns(PRICES, signal), [0, 0, 12 / 11 - 1, -0.25, 0])


def test_bad_parameters():
    check_raises(ValueError, crossover_signal, PRICES, 0, 2)
    check_raises(ValueError, crossover_signal, PRICES, 2, 2)
