def value_of_limit(sides: int, limit: int) -> float:
    """The expected points of one turn if you stop as soon as you have at least limit points."""
    # From many points to few, because every roll only adds points.
    value = [float(points) for points in range(limit + sides + 1)]
    for points in range(limit - 1, -1, -1):
        value[points] = sum(value[points + roll] for roll in range(2, sides + 1)) / sides
    return value[0]
