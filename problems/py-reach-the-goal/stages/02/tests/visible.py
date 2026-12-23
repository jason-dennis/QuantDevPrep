from goal import exact_chances, simulate
from qdp_test import check_close, check_eq


def test_example():
    check_close(exact_chances(4, 0.4, lambda m: 1), [0, 8 / 65, 4 / 13, 38 / 65, 1])
    check_close(exact_chances(4, 0.4, lambda m: min(m, 4 - m)), [0, 0.16, 0.4, 0.64, 1])


def test_like_the_simulation():
    def plan(m):
        return 1 + m % 3 if 4 < m < 26 else 1

    exact = exact_chances(30, 0.47, plan)
    share, error = simulate(11, 30, 0.47, plan, games=20_000)
    check_close(share, exact[11], 5 * error)
