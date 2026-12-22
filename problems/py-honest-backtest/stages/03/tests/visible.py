import math

import pandas as pd
from backtest import summary
from qdp_test import check_close, check_eq


def test_example():
    result = summary(pd.Series([0.1, -0.5, 0.2, 0.0, 1.0]))
    check_close(result["total_return"], 0.32)
    check_close(result["max_drawdown"], 0.5)
    check_eq(result["longest_drawdown"], 3)
    check_close(result["volatility"], pd.Series([0.1, -0.5, 0.2, 0.0, 1.0]).std() * math.sqrt(252))


def test_loss_on_the_first_day():
    result = summary(pd.Series([-0.1, 0.0]))
    check_close(result["max_drawdown"], 0.1)
    check_eq(result["longest_drawdown"], 2)
