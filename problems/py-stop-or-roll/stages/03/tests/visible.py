import numpy as np
from dice_game import play_risky, risky_value
from qdp_test import check, check_close, check_eq, check_raises


def test_value():
    check_close(risky_value(), 8.141795, 1e-6)
    check_raises(ValueError, risky_value, 1)


def test_example():
    rolls = np.array([[6, 5, 1, 4], [2, 1, 6, 6], [3, 3, 3, 1], [2, 3, 2, 2]])
    check_eq(play_risky(rolls, 10).tolist(), [11, 0, 0, 9])


def test_simulation_agrees():
    rolls = np.random.default_rng(1).integers(1, 7, (200_000, 60))
    results = play_risky(rolls, 20)
    check(abs(results.mean() - risky_value()) < 4 * results.std() / 200_000 ** 0.5)
