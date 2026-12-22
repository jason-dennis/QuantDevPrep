from functools import cache

from dice_game import game_value, stop_limits
from qdp_test import check_close, check_eq


def test_compare_with_recursion():
    for sides in (1, 2, 6, 13):
        for cost in (0.0, 0.25, 1.0, 2.5, 7.5):
            @cache
            def simple(rolls):
                if rolls == 0:
                    return 0.0
                return max(0.0, sum(max(r, simple(rolls - 1)) for r in range(1, sides + 1)) / sides - cost)

            for rolls in range(12):
                check_close(game_value(rolls, sides, cost), simple(rolls))
                expected = [min(r for r in range(1, sides + 1) if r >= simple(left) - 1e-9)
                            for left in reversed(range(rolls))]
                check_eq(stop_limits(rolls, sides, cost), expected)


def test_equal_means_stop():
    # One roll of a die with 5 sides is worth exactly 3.
    check_eq(stop_limits(2, 5), [3, 1])


def test_very_expensive_game():
    check_eq(stop_limits(3, 6, 100.0), [1, 1, 1])
