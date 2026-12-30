from dice import value_of_limit
from qdp_test import check, check_close


def _slow(sides, limit, points=0):
    if points >= limit:
        return points
    return sum(_slow(sides, limit, points + roll) for roll in range(2, sides + 1)) / sides


def test_against_all_games():
    for sides in (2, 3, 6, 10):
        for limit in range(13):
            check_close(value_of_limit(sides, limit), _slow(sides, limit), 1e-9)


def test_large_limit():
    check(0 <= value_of_limit(6, 100_000) < 1e-9)
    check(value_of_limit(1_000, 500) > 250)
