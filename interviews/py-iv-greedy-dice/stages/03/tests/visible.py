from dice import Duel
from qdp_test import check, check_close, check_eq


def test_example():
    duel = Duel(2, sides=2)
    check_close(duel.chance(0, 0), 2 / 3, 1e-6)
    check_eq(duel.should_roll(0, 0, 2), False)
    check_eq(duel.should_roll(0, 0, 0), True)


def test_the_first_player_has_an_advantage():
    check(0.5 < Duel(20).chance(0, 0) < 0.8)
