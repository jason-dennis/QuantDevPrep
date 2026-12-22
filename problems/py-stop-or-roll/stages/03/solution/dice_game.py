import numpy as np


def _check(rolls: int, sides: int, cost: float) -> None:
    if rolls < 0 or sides < 1 or cost < 0:
        raise ValueError("rolls and cost must not be negative, and a die needs a side")


def _values(rolls: int, sides: int, cost: float) -> list[float]:
    """What it is worth to have 0, 1, 2, ... rolls left, before we decide to roll."""
    values = [0.0]
    for _ in range(rolls):
        after = values[-1]
        next_roll = sum(max(result, after) for result in range(1, sides + 1)) / sides - cost
        values.append(max(0.0, next_roll))
    return values


def game_value(rolls: int, sides: int = 6, cost: float = 0.0) -> float:
    """The average result of the game if we always decide in the best way."""
    _check(rolls, sides, cost)
    return _values(rolls, sides, cost)[-1]


def stop_limits(rolls: int, sides: int = 6, cost: float = 0.0) -> list[int]:
    """For every roll of the game, the smallest result that we should keep."""
    _check(rolls, sides, cost)
    values = _values(rolls, sides, cost)
    # After roll number i, there are rolls - i left.
    return [
        next(result for result in range(1, sides + 1) if result >= values[left] - 1e-9)
        for left in range(rolls - 1, -1, -1)
    ]


def risky_value(sides: int = 6) -> float:
    """The average result of the risky game if we always decide in the best way."""
    if sides < 2:
        raise ValueError("the die needs at least 2 sides")
    # One more roll wins (2 + ... + sides) / sides on average and loses points / sides.
    # So from this number of points on, it is never better to roll.
    enough = sum(range(2, sides + 1))
    value = [float(points) for points in range(enough + sides + 1)]
    for points in range(enough - 1, -1, -1):
        roll = sum(value[points + result] for result in range(2, sides + 1)) / sides
        value[points] = max(float(points), roll)
    return value[0]


def play_risky(rolls: np.ndarray, stop_at: int) -> np.ndarray:
    """The result of every game with given rolls and a fixed limit."""
    rolls = np.asarray(rolls)
    points = np.cumsum(rolls, axis=1)
    columns = rolls.shape[1]
    # argmax returns the first True, and 0 if there is none.
    lost = rolls == 1
    done = points >= stop_at
    first_lost = np.where(lost.any(axis=1), lost.argmax(axis=1), columns)
    first_done = np.where(done.any(axis=1), done.argmax(axis=1), columns)
    last = np.minimum(first_done, columns - 1)
    result = points[np.arange(len(rolls)), last]
    return np.where(first_lost <= first_done, np.where(first_lost < columns, 0, result), result)
