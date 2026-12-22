from functools import cache

import numpy as np
from dice_game import play_risky, risky_value
from qdp_test import check_close, check_eq


def test_values_of_other_dice():
    for sides in (2, 3, 4, 10, 12):
        far = 400

        @cache
        def simple(points):
            if points > far:
                return float(points)
            return max(float(points), sum(simple(points + r) for r in range(2, sides + 1)) / sides)

        for points in range(far, -1, -50):
            simple(points)
        check_close(risky_value(sides), simple(0), 1e-6)


def test_compare_games_with_a_loop():
    rng = np.random.default_rng(2)
    for stop_at in (1, 2, 7, 15, 1_000):
        rolls = rng.integers(1, 9, (400, 7))
        copy = rolls.copy()
        expected = []
        for row in rolls.tolist():
            total = 0
            for roll in row:
                total += roll
                if roll == 1:
                    total = 0
                    break
                if total >= stop_at:
                    break
            expected.append(total)
        check_eq(play_risky(rolls, stop_at).tolist(), expected)
        check_eq(rolls.tolist(), copy.tolist())


def test_one_column():
    check_eq(play_risky(np.array([[1], [2], [6]]), 1).tolist(), [0, 2, 6])
    check_eq(play_risky(np.array([[1], [2], [6]]), 5).tolist(), [0, 2, 6])


def test_large_die():
    check_close(risky_value(100) > 1_000, True)
