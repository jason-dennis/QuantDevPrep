from dice_game import game_value, stop_limits
from qdp_test import check_close, check_eq, check_raises


def test_values():
    check_close(game_value(2, 6, 1.0), 17 / 6)
    check_close(game_value(5, 6, 4.0), 0.0)
    check_close(game_value(3), 14 / 3)


def test_limits():
    check_eq(stop_limits(3), [5, 4, 1])
    check_eq(stop_limits(3, 6, 1.0), [3, 3, 1])
    check_eq(stop_limits(0), [])


def test_bad_parameters():
    check_raises(ValueError, stop_limits, -1)
    check_raises(ValueError, game_value, 1, 6, -0.5)
