import numpy as np
from luck import interval
from qdp_test import check, check_close, check_eq


def test_every_day_has_the_same_chance():
    n = 7
    counts = np.zeros(n)

    def count(sample):
        check_eq(len(sample), n)
        np.add.at(counts, sample.astype(int), 1)
        return 0.0

    interval(np.arange(float(n)), count, samples=6000, block=3)
    check_close(counts / counts.sum(), [1 / n] * n, 0.01)


def test_whole_year_as_one_block():
    values = np.random.default_rng(1).normal(0, 1, 50)
    # The mean of a turned circle is always the same.
    check_close(interval(values, np.mean, block=50), (values.mean(), values.mean()), 1e-12)


def test_first_days_are_random():
    firsts = []
    interval(np.arange(20.0), lambda s: firsts.append(int(s[0])) or 0.0, samples=3000, block=6)
    check_eq(sorted(set(firsts)), list(range(20)))
