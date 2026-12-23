from goal import exact_chances
from qdp_test import check, check_close, check_eq, check_raises


def test_formula():
    r = 0.52 / 0.48
    expected = [(1 - r**m) / (1 - r**1000) for m in range(1001)]
    result = exact_chances(1000, 0.48, lambda m: 1)
    check_eq(len(result), 1001)
    check_close(result, expected, 1e-9)
    check_close(exact_chances(200, 0.5, lambda m: 1), [m / 200 for m in range(201)], 1e-9)


def test_fair_game_is_always_the_same():
    # If the game is fair, no plan changes the chance.
    check_close(exact_chances(50, 0.5, lambda m: min(m, 50 - m)), [m / 50 for m in range(51)], 1e-9)


def test_small_and_wrong():
    check_close(exact_chances(1, 0.3, lambda m: 1), [0, 1])
    check_close(exact_chances(2, 0.3, lambda m: 1), [0, 0.3, 1])
    check_raises(ValueError, exact_chances, 5, 0.3, lambda m: m)
    check_raises(ValueError, exact_chances, 5, 0, lambda m: 1)
