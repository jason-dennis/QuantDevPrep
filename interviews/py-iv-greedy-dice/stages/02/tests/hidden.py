from dice import best_turn, value_of_limit
from qdp_test import check, check_close, check_eq


def test_no_other_limit_is_better():
    for sides in (2, 3, 4, 6, 8, 12, 20):
        limit, value = best_turn(sides)
        values = [value_of_limit(sides, n) for n in range(3 * limit)]
        check_close(value, max(values), 1e-9)
        check(all(values[n] < value - 1e-12 for n in range(limit - sides if limit > sides else 0)))


def test_more_bad_sides():
    # 3, 4, 5 and 6 are good: 18 points against 2 bad sides.
    limit, value = best_turn(6, 2)
    check_eq(limit, 9)

    def play(points):
        return points if points >= 9 else sum(play(points + roll) for roll in (3, 4, 5, 6)) / 6

    check_close(value, play(0), 1e-9)
    check_eq(best_turn(6, 5), (2, 1.0))
    check_eq(best_turn(10, 3)[0], 17)


def test_a_large_die():
    limit, value = best_turn(100)
    check_eq(limit, 5_049)
    check_close(value, value_of_limit(100, 5_049), 1e-6)
