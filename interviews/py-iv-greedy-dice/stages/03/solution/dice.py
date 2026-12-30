from functools import cache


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


class Duel:
    """Two players. Whoever first has at least target points wins."""

    def __init__(self, target: int, sides: int = 6):
        self.target = target
        self.sides = sides
        # The chance to win for the player whose turn it is, by (my points, points of the other)
        self._start: dict[tuple[int, int], float] = {}
        for total in range(2 * (target - 1), -1, -1):
            for mine in range(max(0, total - target + 1), min(target - 1, total) + 1):
                if mine <= total - mine:
                    self._solve(mine, total - mine)

    def chance(self, mine: int, other: int, turn: int = 0) -> float:
        """The chance that the player whose turn it is wins, if both play perfectly."""
        if mine + turn >= self.target:
            return 1.0
        return max(self._stop(mine, other, turn), self._roll(mine, other, turn))

    def should_roll(self, mine: int, other: int, turn: int) -> bool:
        """Whether another roll is better than stopping."""
        if mine + turn >= self.target:
            return False
        return self._roll(mine, other, turn) > self._stop(mine, other, turn) + 1e-12

    def _stop(self, mine: int, other: int, turn: int) -> float:
        return 0.0 if turn == 0 else 1 - self._start[other, mine + turn]

    def _roll(self, mine: int, other: int, turn: int) -> float:
        return self._values(mine, other, 1 - self._start[other, mine])[turn]

    @cache
    def _values(self, mine: int, other: int, after_bad: float) -> list[float]:
        """For each number of points in this turn: the chance to win if I roll now."""
        need = self.target - mine
        best = [1.0] * (need + self.sides)
        roll = [1.0] * (need + self.sides)
        for turn in range(need - 1, -1, -1):
            roll[turn] = (after_bad + sum(best[turn + r] for r in range(2, self.sides + 1))) / self.sides
            stop = 1 - self._start[other, mine + turn] if turn > 0 else 0.0
            best[turn] = max(roll[turn], stop)
        return roll

    def _first(self, mine: int, other: int, after_bad: float) -> float:
        need = self.target - mine
        best = [1.0] * (need + self.sides)
        for turn in range(need - 1, -1, -1):
            value = (after_bad + sum(best[turn + r] for r in range(2, self.sides + 1))) / self.sides
            best[turn] = max(value, 1 - self._start[other, mine + turn]) if turn > 0 else value
        return best[0]

    def _solve(self, a: int, b: int) -> None:
        # A bad roll changes only whose turn it is, so these two values need each other.
        # Repeat until nothing changes any more. Each round makes the mistake much smaller.
        first = second = 0.5
        while True:
            new_first = self._first(a, b, 1 - second)
            new_second = self._first(b, a, 1 - new_first) if a != b else new_first
            change = abs(new_first - first) + abs(new_second - second)
            first, second = new_first, new_second
            if change < 1e-13:
                break
        self._start[a, b], self._start[b, a] = first, second
