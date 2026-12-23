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


def exact_chances(goal, win, plan) -> list[float]:
    """The chance to reach the goal with 0, 1, ..., goal coins."""
    _check(goal, win, plan)
    # chance[m] - win * chance[m + bet] - (1 - win) * chance[m - bet] = 0
    matrix = np.eye(goal + 1)
    for m in range(1, goal):
        bet = plan(m)
        matrix[m, m + bet] -= win
        matrix[m, m - bet] -= 1 - win
    right = np.zeros(goal + 1)
    right[goal] = 1.0
    return [float(c) for c in np.linalg.solve(matrix, right)]


def best_plan(goal, win, rounds) -> tuple[list[float], list[int]]:
    """The best chances with this number of rounds, and the best first bets."""
    _check(goal, win)
    if rounds < 0:
        raise ValueError("rounds cannot be negative")
    chances = np.zeros(goal + 1)
    chances[goal] = 1.0
    bets = [0] * (goal + 1)
    for round_ in range(rounds):
        new = chances.copy()
        for m in range(1, goal):
            most = min(m, goal - m)
            # The chances for the bets 0, 1, ..., most
            after = win * chances[m:m + most + 1] + (1 - win) * chances[m - most:m + 1][::-1]
            new[m] = after.max()
            if round_ == rounds - 1:
                bets[m] = int(np.argmax(after >= new[m] - 1e-12))
        chances = new
    return [float(c) for c in chances], bets
