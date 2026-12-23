import numpy as np
import pandas as pd
from luck import interval
from qdp_test import check, check_close, check_eq


def test_level():
    values = np.random.default_rng(2).normal(10, 3, 500)
    error = values.std() / np.sqrt(500)
    low, high = interval(values, np.mean, level=0.5, samples=5000)
    check_close([low, high], [values.mean() - 0.674 * error, values.mean() + 0.674 * error], 0.02)


def test_other_statistics():
    values = pd.Series(np.random.default_rng(3).exponential(1, 800), index=range(5000, 5800))
    low, high = interval(values, np.median, samples=1000)
    check(low < values.median() < high)
    # The standard error of the median is 1 / (2 f sqrt(n)), and here f is about 0.5.
    check(0.09 < high - low < 0.2)


def test_the_size_of_a_sample():
    sizes = set()
    interval([1.0, 2.0, 3.0], lambda v: sizes.add(len(v)) or 0.0, samples=50)
    check_eq(sizes, {3})


def test_global_random_numbers_do_not_matter():
    values = [1.0, 5.0, 2.0, 8.0]
    np.random.seed(1)
    first = interval(values, np.mean)
    np.random.seed(2)
    check_eq(interval(values, np.mean), first)
    check(first != interval(values, np.mean, seed=1, samples=7))
    # And other programs can use them without being disturbed.
    np.random.seed(5)
    interval(values, np.mean)
    after = float(np.random.random())
    np.random.seed(5)
    check_eq(after, float(np.random.random()))
    check_eq(values, [1.0, 5.0, 2.0, 8.0])


def test_two_values():
    # The mean is 0, 0.5 or 1 with the probabilities 1/4, 1/2 and 1/4.
    seen = []
    interval([0.0, 1.0], lambda v: seen.append(float(v.mean())) or 0.0, samples=8000)
    for value, share in ((0.0, 0.25), (0.5, 0.5), (1.0, 0.25)):
        check_close(seen.count(value) / 8000, share, 0.03)
