import numpy as np
import pandas as pd
from news import event_returns
from qdp_test import check_close, check_eq

DAYS = pd.bdate_range("2024-01-01", periods=12)


def _prices():
    rng = np.random.default_rng(1)
    return pd.DataFrame(100 * np.exp(np.cumsum(rng.normal(0, 0.02, (12, 3)), axis=0)), index=DAYS, columns=list("ABC"))


def test_the_right_days():
    prices = _prices()
    returns = prices / prices.shift(1) - 1
    own = returns.sub(returns.mean(axis=1), axis=0)
    events = pd.DataFrame({"date": [DAYS[5], DAYS[3]], "symbol": ["C", "A"]}, index=["x", "y"])
    result = event_returns(prices, events, 2, 3)
    check_eq(list(result.columns), [-2, -1, 0, 1, 2, 3])
    check_eq(list(result.index), ["x", "y"])
    for offset in range(-2, 4):
        check_close(result.loc["x", offset], own["C"].iloc[5 + offset], 1e-12)
        check_close(result.loc["y", offset], own["A"].iloc[3 + offset], 1e-12)


def test_weekend():
    prices = _prices()
    sunday, monday = pd.Timestamp("2024-01-07"), pd.Timestamp("2024-01-08")
    events = pd.DataFrame({"date": [sunday, monday], "symbol": ["A", "A"]})
    result = event_returns(prices, events, 1, 1)
    check_eq(len(result), 2)
    check_eq(list(result.loc[0]), list(result.loc[1]))


def test_events_at_the_border():
    prices = _prices()
    dates = [DAYS[0], DAYS[1], DAYS[2], DAYS[10], DAYS[11], pd.Timestamp("2025-01-01"), pd.Timestamp("2020-01-01")]
    events = pd.DataFrame({"date": dates, "symbol": "B"})
    check_eq(list(event_returns(prices, events, 1, 1).index), [2, 3])
    check_eq(list(event_returns(prices, events, 0, 0).index), [1, 2, 3, 4])


def test_missing_prices():
    prices = _prices()
    prices.loc[DAYS[4], "A"] = np.nan
    events = pd.DataFrame({"date": [DAYS[3], DAYS[2], DAYS[4], DAYS[4]], "symbol": ["A", "A", "B", "unknown"]})
    result = event_returns(prices, events, 0, 1)
    check_eq(list(result.index), [1, 2])
    b, c = (prices[s].iloc[4] / prices[s].iloc[3] - 1 for s in "BC")
    check_close(result.loc[2, 0], b - (b + c) / 2, 1e-12)


def test_nothing_left():
    prices = _prices()
    before = prices.copy()
    events = pd.DataFrame({"date": [DAYS[0]], "symbol": ["A"]})
    result = event_returns(prices, events, 1, 2)
    check_eq(result.shape, (0, 4))
    check_eq(list(result.columns), [-1, 0, 1, 2])
    check_eq(prices.equals(before), True)
    check_eq(list(events.columns), ["date", "symbol"])
