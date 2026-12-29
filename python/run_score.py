"""Runs a strategy on some days and writes one JSON object per line.

    python run_score.py FOLDER OUTPUT_FILE SEED...

FOLDER contains market.py and strategy.py. The strategy may print to the
standard output, so the results go into a file.
"""

import json
import math
import sys
import time
import traceback


def clean(value):
    value = float(value)
    return value if math.isfinite(value) else None


def main() -> int:
    folder, output, *seeds = sys.argv[1:]
    sys.path.insert(0, folder)
    with open(output, "w", encoding="utf-8") as file:
        for seed in map(int, seeds):
            start = time.perf_counter()
            try:
                import market
                import strategy

                day = market.run_day(strategy.Strategy, seed)
                line = {
                    "seed": seed,
                    "result": clean(day["result"]),
                    "ms": (time.perf_counter() - start) * 1000,
                    "details": {name: clean(value) for name, value in day["details"].items()},
                    "chart": [clean(value) for value in day["chart"]],
                }
            except Exception as error:  # noqa: BLE001 - everything goes to the user
                traceback.print_exc()
                file.write(json.dumps({"seed": seed, "error": f"{type(error).__name__}: {error}"}) + "\n")
                return 1
            file.write(json.dumps(line) + "\n")
            file.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main())
