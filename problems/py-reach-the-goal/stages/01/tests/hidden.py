from goal import simulate
from qdp_test import check, check_close, check_eq, check_raises


def test_known_results():
    # For a bet of 1, there is a formula: (1 - r**m) / (1 - r**goal) with r = lose / win.
    for win in (0.4, 0.48, 0.55):
        r = (1 - win) / win
        expected = (1 - r**12) / (1 - r**20)
        check_close(simulate(12, 20, win, lambda m: 1, games=20_000, seed=3)[0], expected, 0.02)


def test_all_in():
    # 1 -> 2 -> 4 -> 8 needs three wins in a row.
    check_close(simulate(1, 8, 0.6, lambda m: min(m, 8 - m), games=20_000)[0], 0.216, 0.015)


def test_nothing_to_play():
    check_close(simulate(0, 5, 0.5, lambda m: 1), (0.0, 0.0))
    check_close(simulate(5, 5, 0.5, lambda m: 1), (1.0, 0.0))
    check_close(simulate(1, 1, 0.5, lambda m: 1), (1.0, 0.0))


def test_seed_and_late_mistakes():
    a = simulate(5, 10, 0.5, lambda m: 1, games=500, seed=1)
    check_eq(a, simulate(5, 10, 0.5, lambda m: 1, games=500, seed=1))
    check(a != simulate(5, 10, 0.5, lambda m: 1, games=500, seed=2))
    # The mistake is at 9 coins, although we begin with 1.
    check_raises(ValueError, simulate, 1, 10, 0.5, lambda m: 1 if m < 9 else 2)
