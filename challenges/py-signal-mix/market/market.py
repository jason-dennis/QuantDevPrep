"""Three years with 60 shares and 30 signals. Most of the signals are useless."""

import numpy as np

DAYS = 750
STOCKS = 60
SIGNALS = 30
WARM_UP = 60


def run_day(make_strategy, seed):
    rng = np.random.default_rng(seed)
    # A few hidden causes really move the prices a little.
    causes = 6
    strength = rng.uniform(0.02, 0.06, causes) * rng.choice([1, 1, 1, -1], causes)
    # Some of them stop working one day.
    stops = np.where(rng.random(causes) < 0.35, rng.integers(200, DAYS, causes), DAYS)
    # Many signals show the same cause, so they are not new information.
    shows = rng.integers(0, causes, SIGNALS)
    clear = np.where(rng.random(SIGNALS) < 0.5, rng.uniform(0.3, 0.9, SIGNALS), 0)  # 0: only noise
    crowd = rng.normal(0, 1, (DAYS, STOCKS, 2))  # noise that several signals have in common
    crowd_share = rng.uniform(0, 0.7, (SIGNALS, 2)) * (rng.random((SIGNALS, 2)) < 0.4)

    strategy = make_strategy(SIGNALS)
    chart, scores = [], []
    total = 0.0
    for day in range(DAYS):
        cause = rng.normal(0, 1, (STOCKS, causes))
        signals = cause[:, shows] * clear + crowd[day] @ crowd_share.T + rng.normal(0, 1, (STOCKS, SIGNALS)) * np.sqrt(1 - clear**2)
        signals = (signals - signals.mean(axis=0)) / signals.std(axis=0)
        returns = cause @ (strength * (day < stops)) + rng.standard_t(4, STOCKS) / np.sqrt(2)
        returns -= returns.mean()

        guess = np.asarray(strategy.predict(signals.copy()), dtype=float)
        if guess.shape != (STOCKS,) or not np.isfinite(guess).all():
            raise ValueError(f"predict must return {STOCKS} numbers")
        if day >= WARM_UP:
            spread = guess.std()
            score = float(((guess - guess.mean()) / spread * returns).mean() / returns.std()) if spread > 1e-12 else 0.0
            scores.append(score)
            total += score
            chart.append(total)
        strategy.learn(signals.copy(), returns * 0.02)
    scores = np.array(scores)
    return {
        "result": 100 * float(scores.mean()),
        "details": {"Average correlation in %": 100 * float(scores.mean()), "Good days in %": 100 * float((scores > 0).mean()),
                    "First half in %": 100 * float(scores[: len(scores) // 2].mean()),
                    "Second half in %": 100 * float(scores[len(scores) // 2 :].mean())},
        "chart": chart[::4],
    }
