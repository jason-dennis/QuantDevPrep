import numpy as np
import pandas as pd
from luck import luck_probability
from qdp_test import check, check_close, check_eq, check_raises


def test_useless_strategies_are_rarely_good():
    # If nothing is real, a result below 0.1 should happen in about 10 percent of the cases.
    rng = np.random.default_rng(5)
    small = 0
    for i in range(100):
        returns = pd.DataFrame(rng.normal(0, 1, (120, 8)))
        small += luck_probability(returns, samples=100, seed=i).min() < 0.1
    check(2 <= small <= 22)


def test_copies_do_not_count_more():
    # 30 times the same strategy is only one attempt. Drawing columns for themselves would not see that.
    rng = np.random.default_rng(6)
    one = rng.normal(0.09, 1, 400)
    alone = luck_probability(pd.DataFrame({"a": one}), samples=2000)["a"]
    many = luck_probability(pd.DataFrame({i: one for i in range(30)}), samples=2000)
    check_close(many.to_numpy(), [alone] * 30, 0.02)
    check(alone < 0.12)


def test_constant_columns():
    returns = pd.DataFrame({"zero": [0.0] * 50, "one": [1.0] * 50, "x": np.random.default_rng(1).normal(0, 1, 50)})
    before = returns.copy()
    result = luck_probability(returns, samples=200)
    check_close(result["zero"], 1.0)
    check_close(result["one"], 1.0)
    check(returns.equals(before))


def test_blocks():
    rng = np.random.default_rng(9)
    values = [0.0]
    for step in rng.normal(0, 1, 999):
        values.append(0.9 * values[-1] + step)
    series = pd.Series(values) - np.mean(values) + 0.25
    returns = pd.DataFrame({"a": series})
    check(luck_probability(returns, samples=1000)["a"] < 0.03)
    check(luck_probability(returns, samples=1000, block=50)["a"] > 0.1)


def test_errors():
    check_raises(ValueError, luck_probability, pd.DataFrame({"a": []}))
    check_raises(ValueError, luck_probability, pd.DataFrame(index=range(5)))
    check_raises(ValueError, luck_probability, pd.DataFrame({"a": [1.0]}), 10, 0, 2)


def test_many_strategies():
    returns = pd.DataFrame(np.random.default_rng(2).normal(0, 1, (500, 100)))
    result = luck_probability(returns)
    check_eq(len(result), 100)
    check(((result > 0) & (result <= 1)).all())
