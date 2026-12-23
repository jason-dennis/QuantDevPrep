from functools import cache

from goal import best_plan, exact_chances
from qdp_test import check, check_close, check_eq, check_raises


def test_compare_with_recursion():
    for goal in (1, 2, 5, 9, 12):
        for win in (0.3, 0.5, 0.65):
            @cache
            def best(m, rounds):
                if m in (0, goal) or rounds == 0:
                    return float(m == goal), 0
                options = [win * best(m + b, rounds - 1)[0] + (1 - win) * best(m - b, rounds - 1)[0]
                           for b in range(min(m, goal - m) + 1)]
                top = max(options)
                return top, next(b for b, o in enumerate(options) if o >= top - 1e-12)

            for rounds in range(6):
                chances, bets = best_plan(goal, win, rounds)
                check_close(chances, [best(m, rounds)[0] for m in range(goal + 1)], 1e-12)
                check_eq(bets, [best(m, rounds)[1] for m in range(goal + 1)])


def test_everything_at_once_is_best_in_a_bad_game():
    chances, _ = best_plan(64, 0.4, 100)
    check_close(chances, exact_chances(64, 0.4, lambda m: min(m, 64 - m)), 1e-9)


def test_small_steps_are_best_in_a_good_game():
    chances, _ = best_plan(20, 0.6, 1500)
    check_close(chances, exact_chances(20, 0.6, lambda m: 1), 1e-6)


def test_errors_and_speed():
    check_raises(ValueError, best_plan, 5, 0.5, -1)
    check_raises(ValueError, best_plan, 0, 0.5, 1)
    check_raises(ValueError, best_plan, 5, 1, 1)
    chances, bets = best_plan(200, 0.49, 200)
    check(all(a <= b + 1e-12 for a, b in zip(chances, chances[1:])))
    check_eq(len(bets), 201)
