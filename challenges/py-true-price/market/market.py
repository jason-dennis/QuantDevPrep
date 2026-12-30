"""One day with one price and five sources that are all a bit wrong."""

import numpy as np

STEPS = 4_000
SOURCES = 5


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    # The true price moves randomly, and sometimes it jumps.
    moves = rng.normal(0, 0.03, STEPS) + (rng.random(STEPS) < 0.002) * rng.normal(0, 1.5, STEPS)
    true = 100 + np.cumsum(moves)

    noise = rng.uniform(0.02, 0.25, SOURCES)  # some sources are much more exact than others
    delay = rng.permutation([0, 1, 2, 4, 10])  # in steps
    share = rng.uniform(0.3, 0.95, SOURCES)  # how often a source says something
    wrong = rng.uniform(0.001, 0.02, SOURCES)  # how often it says complete nonsense
    offset = rng.normal(0, 0.12, SOURCES)
    offset -= offset.mean()  # some sources are always a bit too high, others too low
    shown = np.full((STEPS, SOURCES), np.nan)
    for s in range(SOURCES):
        late = true[np.maximum(np.arange(STEPS) - delay[s], 0)]
        value = late + offset[s] + rng.normal(0, noise[s], STEPS)
        bad = rng.random(STEPS) < wrong[s]
        value = np.where(bad, value * rng.choice([0, 0.1, 0.9, 1.1, 10], STEPS), value)
        shown[:, s] = np.where(rng.random(STEPS) < share[s], value, np.nan)
        # Once a day, each source stops for a while and repeats its last price.
        start = rng.integers(200, STEPS - 400)
        shown[start : start + rng.integers(50, 300), s] = value[start]

    strategy = make_strategy(SOURCES)
    answers = np.zeros(STEPS)
    for step in range(STEPS):
        answer = float(strategy.estimate([None if np.isnan(x) else float(x) for x in shown[step]]))
        if not np.isfinite(answer):
            raise ValueError("estimate must return a normal number")
        answers[step] = answer
    # A few terrible answers count, but not without a limit.
    error = np.minimum(np.abs(answers - true), 5)[50:]
    return {
        "result": -100 * float(error.mean()),
        "details": {"Average error in cents": 100 * float(error.mean()), "Typical error in cents": 100 * float(np.median(error)),
                    "Errors of more than 50 cents": int((error > 0.5).sum())},
        "chart": (-100 * error[: len(error) // 20 * 20].reshape(-1, 20).mean(axis=1)).tolist(),
    }
