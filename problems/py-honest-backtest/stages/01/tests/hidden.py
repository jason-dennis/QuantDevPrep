import numpy as np
import pandas as pd
from backtest import crossover_signal, strategy_returns
from qdp_test import check, check_close


def test_compare_with_a_loop():
    rng = np.random.default_rng(1)
    prices = pd.Series(100 * np.exp(np.cumsum(rng.normal(0, 0.02, 200))), index=pd.bdate_range("2026-01-01", periods=200))
    values = prices.tolist()
    for fast, slow in ((1, 3), (5, 20), (10, 300)):
        signal = crossover_signal(prices, fast, slow)
        expected = [float(i + 1 >= slow and sum(values[i + 1 - fast:i + 1]) / fast > sum(values[i + 1 - slow:i + 1]) / slow + 1e-9)
                    for i in range(200)]
        check_close(signal, expected)
        check(signal.index.equals(prices.index))
    wanted = pd.Series(rng.uniform(-1, 1, 200), index=prices.index)
    expected = [0.0] + [wanted.iloc[i - 1] * (values[i] / values[i - 1] - 1) for i in range(1, 200)]
    check_close(strategy_returns(prices, wanted), expected)


def test_equal_averages_give_no_signal():
    # Every window of 3 and of 9 prices has the same average, apart from rounding errors.
    check_close(crossover_signal(pd.Series([10.1, 20.3, 30.7] * 100), 3, 9), [0.0] * 300)


def test_constant_prices_give_no_signal():
    check_close(crossover_signal(pd.Series([0.1] * 50), 3, 7), [0.0] * 50)


def test_inputs_are_not_changed():
    prices = pd.Series([1.0, 2.0, 3.0])
    signal = pd.Series([1.0, 0.5, 1.0])
    strategy_returns(prices, signal)
    check_close(prices, [1, 2, 3])
    check_close(signal, [1, 0.5, 1])
