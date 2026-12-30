def value_of_limit(sides: int, limit: int) -> float:
    """The expected points of one turn if you stop as soon as you have at least limit points."""
    # From many points to few, because every roll only adds points.
    value = [float(points) for points in range(limit + sides + 1)]
    for points in range(limit - 1, -1, -1):
        value[points] = sum(value[points + roll] for roll in range(2, sides + 1)) / sides
    return value[0]


def best_turn(sides: int, bad: int = 1) -> tuple[int, float]:
    """The smallest number of points at which you should stop, and what a turn is worth then."""
    good = [roll for roll in range(1, sides + 1) if roll > bad]
    # One more roll wins sum(good) / sides on average, and loses points * bad / sides.
    limit = -(-sum(good) // bad)
    value = [float(points) for points in range(limit + sides + 1)]
    for points in range(limit - 1, -1, -1):
        value[points] = sum(value[points + roll] for roll in good) / sides
    return limit, value[0]
