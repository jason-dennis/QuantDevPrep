# Scored challenges

A normal problem is right or wrong. A scored challenge has no perfect solution: you write a trading strategy, it runs on simulated days, and you get points. The better the strategy, the more points.

All markets are simulated. The repository contains no market data, and the results say nothing about real markets.

# Files

Each challenge is a folder `challenges/<id>/`:

- `challenge.json`: the settings
- `description.md`: the statement, in the same Markdown as the problems
- `hints/1.md`, `hints/2.md`, ...: hints, from small to large
- `starter/`: the code that the user begins with
- `market/`: the simulation. The user can read it, but not change it
- `baseline/`: the simple strategy that gets 0 points
- `solution/`: the reference strategy that gets 100 points

For C++, `starter/`, `baseline/` and `solution/` contain `strategy.h`, and `market/` contains `market.h` and `run_day.cpp`. For Python, they contain `strategy.py`, and `market/` contains `market.py`.

The id of a Python challenge begins with `py-`. A challenge has exactly one language.

# challenge.json

- `formatVersion`: 1
- `id`: the same as the name of the folder
- `title`, `summary`: text for the list
- `language`: `cpp` or `python`
- `difficulty`: `Easy`, `Medium` or `Hard`
- `timeLimitSeconds`: for one complete run with all days, without compiling
- `sets`: `practice`, `score` and `final`. Each one has `seeds`, `baseline` and `reference`

A seed is a whole number. The same seed always creates the same day. No seed is in two sets.

`baseline` and `reference` are the average results of these two strategies over all seeds of the set.

# Points

The result of a run is the average over all days. Then:

```
points = 100 * (result - baseline) / (reference - baseline)
```

Less than 0 becomes 0. There is no upper limit, because the reference is not the best possible strategy.

# The three sets

- Practice: as often as you want, with all details of each day.
- Score: as often as you want, but it only shows the points and the result. The best score is kept.
- Final: only once for each challenge. These days were never used before, so this shows whether the strategy is really good, or only fits the days that it has already seen.

# How a run works

C++ is compiled with `-std=c++20 -O2` from `cpp/score_main.cpp` and `market/run_day.cpp`. The include folders are `cpp/`, the market and the folder with `strategy.h`:

```
program OUTPUT_FILE SEED...
```

Python uses the same environment as the Python problems:

```
python python/run_score.py FOLDER OUTPUT_FILE SEED...
```

`FOLDER` contains `market.py` and `strategy.py`.

Both write one JSON object per line and per day into the output file:

```
{"seed": 1, "result": 12.5, "ms": 20.1, "details": {"Profit": 20, "Fees": 7.5}, "chart": [0, 1.5]}
{"seed": 2, "error": "route: the parts are more than the order"}
```

- After an error, the program stops with exit code 1.
- After a crash or at the time limit, the last line can be incomplete. In C++, it still contains the seed.
- `result` is `null` if it is not a finite number. This counts as an error.
- `details` are numbers for a table, and `chart` is a line over the day.

A run with an error has no points.

# Write a new challenge

- The strategy must never see the future. The market gives it only what is known at this moment.
- Draw the same random numbers no matter what the strategy does. Then two strategies can be compared on the same days.
- In C++, use only `qdp::Random`. The distributions of the standard library give different numbers on different computers.
- Check every value that the strategy returns, and throw an error with a clear text.
- Create a new `Strategy` for each day.
