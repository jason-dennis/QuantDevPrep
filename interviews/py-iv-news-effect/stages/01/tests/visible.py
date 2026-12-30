import pandas as pd
from news import event_returns
from qdp_test import check_eq, check_frame

DAYS = pd.to_datetime(["2024-01-01", "2024-01-02", "2024-01-03"])


def test_example():
    prices = pd.DataFrame({"A": [100.0, 110, 110], "B": [50.0, 50, 51]}, index=DAYS)
    events = pd.DataFrame({"date": [DAYS[1], DAYS[0]], "symbol": ["A", "B"]})
    result = event_returns(prices, events, 0, 1)
    check_eq(list(result.index), [0])
    check_frame(result, pd.DataFrame([[0.05, -0.01]], index=[0], columns=[0, 1]))
