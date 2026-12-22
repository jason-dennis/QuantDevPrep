def game_value(rolls: int, sides: int = 6) -> float:
    """The average result of the game if we always decide in the best way."""
    if rolls < 0 or sides < 1:
        raise ValueError("rolls must not be negative, and a die needs a side")
    value = 0.0  # without any roll left
    for _ in range(rolls):
        # Every result is worth itself, or what we expect from the remaining rolls.
        value = sum(max(result, value) for result in range(1, sides + 1)) / sides
    return value
