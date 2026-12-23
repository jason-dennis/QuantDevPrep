import math

import numpy as np


def _check(goal, win, plan=None):
    if goal < 1 or not 0 < win < 1:
        raise ValueError("wrong goal or probability")
    if plan is not None:
        for m in range(1, goal):
            if not 1 <= plan(m) <= min(m, goal - m):
                raise ValueError(f"wrong bet with {m} coins")


def simulate(money, goal, win, plan, games=10_000, seed=0) -> tuple[float, float]:
    """The share of games that reach the goal, and its standard error."""
    _check(goal, win, plan)
    bets = np.array([0] + [plan(m) for m in range(1, goal)] + [0])
    rng = np.random.default_rng(seed)
    coins = np.full(games, money)
    playing = np.flatnonzero((coins > 0) & (coins < goal))
    while len(playing):
        bet = bets[coins[playing]]
        coins[playing] += np.where(rng.random(len(playing)) < win, bet, -bet)
        playing = playing[(coins[playing] > 0) & (coins[playing] < goal)]
    share = float((coins == goal).mean())
    return share, math.sqrt(share * (1 - share) / games)
