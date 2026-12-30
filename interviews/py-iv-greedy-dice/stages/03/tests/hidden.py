from dice import Duel
from qdp_test import check, check_close, check_eq


def test_by_hand():
    # One point is missing for both. Any good roll wins.
    duel = Duel(10)
    # p = 5/6 + 1/6 * (1 - p)
    check_close(duel.chance(9, 9), 6 / 7, 1e-6)
    check_close(duel.chance(8, 9), 6 / 7, 1e-6)
    check_eq(duel.chance(5, 5, 5), 1.0)
    check_eq(duel.should_roll(5, 5, 7), False)


def test_the_equations_are_true():
    duel = Duel(25)
    for mine, other in [(0, 0), (10, 3), (3, 10), (24, 0), (0, 24), (17, 17)]:
        for turn in range(0, 25 - mine):
            roll = (1 - duel.chance(other, mine)) / 6
            roll += sum(duel.chance(mine, other, turn + r) for r in range(2, 7)) / 6
            stop = 1 - duel.chance(other, mine + turn) if turn else 0
            check_close(duel.chance(mine, other, turn), max(roll, stop), 1e-6)
            if abs(roll - stop) > 1e-6:
                check_eq(duel.should_roll(mine, other, turn), roll > stop)


def test_risk_more_when_you_are_behind():
    duel = Duel(60)
    limits = []
    for other in (0, 57):
        turn = 0
        while duel.should_roll(0, other, turn):
            turn += 1
        limits.append(turn)
    check(limits[1] > limits[0])
    check(15 <= limits[0] <= 25)
    check(duel.chance(0, 57) < 0.3)
    check_close(duel.chance(0, 0), 0.5395, 0.02)
