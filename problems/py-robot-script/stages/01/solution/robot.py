def run(program: str) -> list[str]:
    """Runs the program and returns everything that the robot has said."""
    values: dict[str, int] = {}
    said = []

    def number(word):
        return int(word) if word.lstrip("-").isdigit() else values.get(word, 0)

    for line in program.splitlines():
        words = line.split("#")[0].split()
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
    return said
