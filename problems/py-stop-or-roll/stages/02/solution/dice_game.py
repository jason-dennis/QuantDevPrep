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
