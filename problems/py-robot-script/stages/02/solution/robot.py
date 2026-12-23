class TooManySteps(Exception):
    """The program has run too long."""


_COMPARE = {
    "<": lambda a, b: a < b,
    ">": lambda a, b: a > b,
    "==": lambda a, b: a == b,
    "!=": lambda a, b: a != b,
}


def run(program: str, max_steps: int = 1_000_000) -> list[str]:
    """Runs the program and returns everything that the robot has said."""
    lines = [words for line in program.splitlines() if (words := line.split("#")[0].split())]
    marks = {words[1]: i for i, words in enumerate(lines) if words[0] == "mark"}
    values: dict[str, int] = {}
    said = []

    def number(word):
        return int(word) if word.lstrip("-").isdigit() else values.get(word, 0)

    position = steps = 0
    while position < len(lines):
        steps += 1
        if steps > max_steps:
            raise TooManySteps
        words = lines[position]
        position += 1
        match words:
            case ["set", name, value]:
                values[name] = number(value)
            case ["add", name, value]:
                values[name] = number(name) + number(value)
            case ["sub", name, value]:
                values[name] = number(name) - number(value)
            case ["mul", name, value]:
                values[name] = number(name) * number(value)
            case ["say", *rest]:
                said.append(" ".join(str(number(word)) for word in rest))
            case ["jump", mark]:
                position = marks[mark]
            case ["jumpif", a, compare, b, mark]:
                if _COMPARE[compare](number(a), number(b)):
                    position = marks[mark]
            case ["stop"]:
                break
    return said
