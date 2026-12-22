import numpy as np
import pandas as pd
from backtest import crossover_signal, looks_ahead
from qdp_test import check_eq

PRICES = pd.Series(100 * np.exp(np.cumsum(np.random.default_rng(1).normal(0, 0.02, 120))),
                   index=pd.bdate_range("2026-01-01", periods=120))


def test_honest_strategies():
    check_eq(looks_ahead(lambda p: (p > p.shift(1)).astype(float), PRICES), False)
    check_eq(looks_ahead(lambda p: crossover_signal(p, 3, 10), PRICES), False)
    check_eq(looks_ahead(lambda p: p.rolling(5).mean(), PRICES), False)


def test_cheating_strategies():
    check_eq(looks_ahead(lambda p: (p > p.mean()).astype(float), PRICES), True)
    check_eq(looks_ahead(lambda p: (p.shift(-1) > p).astype(float), PRICES), True)
