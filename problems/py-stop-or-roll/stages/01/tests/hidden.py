from functools import cache

from dice_game import game_value
from qdp_test import check, check_close


def test_compare_with_recursion():
    @cache
    def simple(rolls, sides):
        if rolls == 0:
            return 0.0
        return sum(max(r, simple(rolls - 1, sides)) for r in range(1, sides + 1)) / sides

    for sides in (1, 2, 6, 20, 37):
        check_close([game_value(n, sides) for n in range(30)], [simple(n, sides) for n in range(30)])


def test_type():
    check(isinstance(game_value(3), float) and isinstance(game_value(0), float))
