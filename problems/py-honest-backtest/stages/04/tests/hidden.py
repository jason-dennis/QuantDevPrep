import numpy as np
import pandas as pd
from backtest import looks_ahead
from qdp_test import check, check_close, check_eq

PRICES = pd.Series(100 * np.exp(np.cumsum(np.random.default_rng(2).normal(0, 0.02, 200))))


def test_more_cheating():
    check_eq(looks_ahead(lambda p: p / p.max(), PRICES), True)
    check_eq(looks_ahead(lambda p: p.rolling(5, center=True).mean(), PRICES), True)
    check_eq(looks_ahead(lambda p: p.where(p > 100).bfill(), PRICES), True)
    check_eq(looks_ahead(lambda p: p.rank(), PRICES), True)


def test_more_honest_strategies():
    check_eq(looks_ahead(lambda p: p.expanding().max() - p, PRICES), False)
    check_eq(looks_ahead(lambda p: p.ewm(span=10).mean(), PRICES), False)
    check_eq(looks_ahead(lambda p: p * 0, PRICES.iloc[:1]), False)


def test_cheating_on_only_one_day_in_the_middle():
    def strategy(prices):
        signal = prices * 0.0
        if len(prices) > 90:
            signal.iloc[80] = 1.0
        return signal

    check_eq(looks_ahead(strategy, PRICES), True)


def test_strategy_that_changes_its_input():
    def strategy(prices):
        prices.iloc[:] = prices.to_numpy() * 2
        return prices.shift(1)

    before = PRICES.copy()
    check_eq(looks_ahead(strategy, PRICES), False)
    check_close(PRICES, before)


def test_small_differences():
    check(not looks_ahead(lambda p: p * 0 + len(p) * 1e-13, PRICES))
    check(looks_ahead(lambda p: p + len(p) * 1e-6, PRICES))
