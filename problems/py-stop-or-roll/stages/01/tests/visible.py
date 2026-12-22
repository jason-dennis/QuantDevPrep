from dice_game import game_value
from qdp_test import check_close, check_raises


def test_example():
    check_close([game_value(1), game_value(2), game_value(3)], [3.5, 4.25, 4.666666666666667])


def test_no_game():
    check_close(game_value(0), 0.0)
    check_raises(ValueError, game_value, -1)
    check_raises(ValueError, game_value, 1, 0)


def test_many_rolls():
    check_close(game_value(10_000, 100), 100.0)
