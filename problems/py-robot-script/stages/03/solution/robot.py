_OPERATIONS = {
    "add": lambda a, b: a + b,
    "sub": lambda a, b: a - b,
    "mul": lambda a, b: a * b,
}
# How many words come after the command
_WORDS = {"set": 2, "add": 2, "sub": 2, "mul": 2, "mark": 1, "jump": 1, "jumpif": 4, "call": 1, "back": 0, "stop": 0}
_COMPARE = {
    "<": lambda a, b: a < b,
    ">": lambda a, b: a > b,
    "==": lambda a, b: a == b,
    "!=": lambda a, b: a != b,
}


class ScriptError(Exception):
    """A mistake in the script. Knows its line, beginning with 1."""

    def __init__(self, line: int, message: str):
        super().__init__(f"line {line}: {message}")
        self.line = line


class TooManySteps(Exception):
    """The program has run too long."""


def _is_number(word: str) -> bool:
    digits = word.removeprefix("-")
    return digits.isascii() and digits.isdigit()


def _is_name(word: str) -> bool:
    return word.isascii() and word.isidentifier()


def _read(program: str) -> tuple[list[tuple[int, list[str]]], dict[str, int]]:
    """The lines with their numbers, and the positions of all marks. Finds all mistakes that need no values."""
    lines = []
    marks: dict[str, int] = {}
    for number, line in enumerate(program.splitlines(), 1):
        words = line.split("#")[0].split()
        if not words:
            continue
        command, *rest = words
        if command != "say" and command not in _WORDS:
            raise ScriptError(number, f"unknown command {command}")
        if command != "say" and len(rest) != _WORDS[command]:
            raise ScriptError(number, f"{command} needs {_WORDS[command]} words")
        if command in ("set", "add", "sub", "mul", "mark") and not _is_name(rest[0]):
            raise ScriptError(number, f"{rest[0]} is not a name")
        if command == "jumpif" and rest[1] not in _COMPARE:
            raise ScriptError(number, f"unknown comparison {rest[1]}")
        used = {"say": rest, "set": rest[1:], "add": rest[1:], "sub": rest[1:], "mul": rest[1:], "jumpif": rest[0:3:2]}
        for word in used.get(command, []):
            if not _is_number(word) and not _is_name(word):
                raise ScriptError(number, f"{word} is neither a number nor a name")
        if command == "mark":
            if rest[0] in marks:
                raise ScriptError(number, f"the mark {rest[0]} exists twice")
            marks[rest[0]] = len(lines)
        lines.append((number, words))
    for number, words in lines:
        if words[0] in ("jump", "jumpif", "call") and words[-1] not in marks:
            raise ScriptError(number, f"there is no mark {words[-1]}")
    return lines, marks


def run(program: str, max_steps: int = 1_000_000, max_depth: int = 1_000) -> list[str]:
    """Runs the program and returns everything that the robot has said."""
    lines, marks = _read(program)
    values: dict[str, int] = {}
    came_from: list[int] = []
    said = []
    position = steps = 0
    while position < len(lines):
        steps += 1
        if steps > max_steps:
            raise TooManySteps
        line, words = lines[position]
        position += 1

        def number(word):
            if _is_number(word):
                return int(word)
            if word not in values:
                raise ScriptError(line, f"{word} has no value")
            return values[word]

        match words:
            case ["set", name, value]:
                values[name] = number(value)
            case ["add" | "sub" | "mul" as command, name, value]:
                values[name] = _OPERATIONS[command](number(name), number(value))
            case ["say", *rest]:
                said.append(" ".join(str(number(word)) for word in rest))
            case ["jump", mark]:
                position = marks[mark]
            case ["jumpif", a, compare, b, mark]:
                if _COMPARE[compare](number(a), number(b)):
                    position = marks[mark]
            case ["call", mark]:
                if len(came_from) == max_depth:
                    raise ScriptError(line, "too many calls inside each other")
                came_from.append(position)
                position = marks[mark]
            case ["back"]:
                if not came_from:
                    raise ScriptError(line, "back without a call")
                position = came_from.pop()
            case ["stop"]:
                break
    return said
