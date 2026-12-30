<div align="center">

# QuantDevPrep

**Practise C++ and Python interview problems the way trading firms ask them:<br>one story, growing requirements, real tools.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Python 3.11+](https://img.shields.io/badge/Python-3.11%2B-3776AB?logo=python&logoColor=white)
![TypeScript](https://img.shields.io/badge/TypeScript-3178C6?logo=typescript&logoColor=white)
![macOS and Fedora](https://img.shields.io/badge/runs%20on-macOS%20%7C%20Fedora-444)
[![MIT licence](https://img.shields.io/badge/licence-MIT-green)](LICENSE)

[Problems](#problems) · [Algorithmic Trading](#algorithmic-trading) · [Interviews](#interviews) · [Drills](#drills) · [Get started](#get-started) · [How it works](#how-it-works) · [Add a problem](#add-your-own-problem)

![The Limit Order Book problem. Stage 2 has passed all tests, and stage 3 is unlocked.](docs/workspace.png)

</div>

Most practice sites ask you for one function and then stop. Real design interviews go on: "Good. Now two threads use it. Now it must not allocate." QuantDevPrep works like that.

- **Problems in stages.** You build something small. When it passes, the next requirement appears, and your own code has to survive it.
- **More than a green tick.** C++ solutions also run with AddressSanitizer and UBSan, and the concurrency problems with ThreadSanitizer. So a data race fails the stage even if all tests pass.
- **Latency, not only correctness.** 17 of the C++ problems have a benchmark that shows p50, p99 and throughput.
- **Trading strategies with a score.** In 13 challenges there is no right or wrong. Your strategy trades in a simulated market, and better decisions get more points.
- **Practice under pressure.** 8 interviews have a time limit, and you see the problem only when the clock is running.
- **Short drills.** 270 quiz questions, 26 data structure scenarios, 90 probability problems and mental maths.
- **On your own computer.** There is no account and no cloud. After the installation, it works offline.

## Problems

74 original problems with 228 stages and more than 1,200 tests. Every stage has a precise statement, and there are hints and a model solution when you are stuck.

**C++**, 52 problems

| Category | Examples |
|---|---|
| Classic OOD | Parking Garage, Elevator Control, Cash Register |
| Trading | Limit Order Book, Margin Desk, Quote Conflator |
| Low-latency & Memory | Slot Map, Small Vector, Frame Reader |
| Concurrency | Single-Producer Queue, Task Runner, Patient Lock |
| C++ Internals | Shared Pointer, Variant, Small String |
| Refactor & Optimize | Slow Trade Archive, Slow Robot Route |
| Find the Bug | Leaky Devices, Shaky Price Board |

**Python**, 22 problems

| Category | Examples |
|---|---|
| Research | Honest Backtest, Regression from Scratch |
| Time Series | Trades and Quotes, Trades from JSON |
| Simulation | Monte Carlo Pricer, Stop or Roll |
| OA Practice | Parcel Lockers, Robot Script |
| Refactor & Optimize | Slow Factor Report |

The [complete list](problems/README.md) is in the `problems` folder.

![The problem list, grouped by category, with the progress of every problem](docs/problems.png)

## Algorithmic Trading

A problem is right or wrong. A challenge has no perfect solution: you write a trading strategy, it runs on simulated days, and you get points.

| Challenge | Language | Difficulty | What you decide |
|---|---|---|---|
| Venue Router | C++ | Medium | How to divide an order between five exchanges |
| Message Budget | C++ | Medium | Which orders and cancels are worth one of your 20 messages per second |
| Place in the Queue | C++ | Medium | When to wait for a good price, and when to buy at once |
| Index and Basket | C++ | Hard | When an index and its 2,000 shares do not fit together |
| Quote Maker | C++ | Hard | At which prices you buy and sell, all day long |
| Slow Publisher | C++ | Hard | Which of 30,000 prices your customers need next |
| Two Lines | C++ | Hard | Whether to wait for a lost packet, ask again, or go on |
| Linked Shares | Python | Medium | When one of two related shares is too expensive |
| The Big Order | Python | Medium | How fast to sell 200,000 shares |
| Nervous Hedge | Python | Medium | How often to protect an option with shares |
| Which Price Is Right | Python | Medium | Which of five price sources you can trust |
| Calm Portfolio | Python | Hard | How to divide your money between 20 shares |
| Weak Signals | Python | Hard | How to make one forecast out of 30 signals |

**The points** compare the average result of your strategy with two others. A simple strategy gets 0 points, and the reference strategy gets 100. You never get less than 0, but more than 100 is possible, because the reference is not perfect.

- **Practice** shows every day in detail, with a chart. Run it as often as you want.
- **Score** uses other days and shows only the points and the average result. Your best score is kept.
- **Final** uses days that you have never seen, and works only once for each challenge. So it shows whether your strategy is good, or only fits the days before.

![The Quote Maker challenge after a practice run, with the points, a table of all days and the chart of one day](docs/trading.png)

All markets are simulated, and there is no market data in this repository. A good score here does not mean that a strategy earns real money. The format of a challenge is described in [docs/scored-challenges.md](docs/scored-challenges.md).

## Interviews

An interview is a problem that you see only after the start. Before that, the app shows a number, the language, the time and the number of stages. Then the clock runs, and nothing stops it: not closing the page, and not restarting the app.

- There are no hints and no model solution. Run and Submit work as usual.
- It ends when all stages are passed, when the time is over, or when you give up. A submission that was sent in time counts, also if its tests finish later.
- Then you see how long each stage took. The interview becomes a normal problem with hints and a solution, and you can finish your code.
- Each interview can be done only once.

If you want to be surprised, do not look into the `interviews` folder. The rules and the format are in [docs/interviews.md](docs/interviews.md).

## Drills

Four kinds of short exercises for the days between the problems. They are the same for C++ and Python.

**Quiz.** 270 questions in 9 sections, from C++ and operating systems to markets and statistics. A question that you know comes back after 1, 3, 7, 14 and then 30 days. One that you do not know comes back on the same day. Everything works with the keyboard.

![A quiz question about sorted data. The wrong option is red, the right one is green, and an explanation follows](docs/quiz.png)

**Choose the structure.** 26 scenarios say what a program has to do, and how often. You write which data structures you take and why, compare your answer with a good one, and then a requirement changes. All your answers are kept.

![The scenario Open Orders with the user's answer next to a good one, and the points to tick](docs/structures.png)

**Probability.** 90 problems with a hint and an explanation, grouped by topic. The mode "Mixed" hides the topic, because it often says how to solve the problem. `3/8`, `0.375` and `37.5%` are all the same answer.

**Mental maths.** Three levels, for 2, 5 or 8 minutes. A right answer is 1 point, a wrong one is -1, and a chart shows your last runs.

The format of the files and all rules are in [docs/drills.md](docs/drills.md).

## Get started

You need macOS or Fedora Linux, Node.js 22.12 or newer, and clang++ or g++ with C++20.

<details>
<summary>Install these on macOS</summary>

Get Node.js from [nodejs.org](https://nodejs.org), and Apple's Command Line Tools with:

```sh
xcode-select --install
```

</details>

<details>
<summary>Install these on Fedora</summary>

```sh
sudo dnf install git nodejs npm clang compiler-rt
```

</details>

```sh
git clone https://github.com/jason-dennis/QuantDevPrep.git
cd QuantDevPrep
npm install
npm start
```

Open http://localhost:4747. Press Ctrl+C in the terminal to stop the app.

**For the Python problems and challenges**, you also need Python 3.11 or newer. Run this once:

```sh
npm run setup-python
```

It downloads NumPy and pandas into an environment of its own, `~/.quantdevprep/python`. The Python of your computer does not change. Everything in C++ works without this step.

<details>
<summary>Your Python is too old, or you want to use another one</summary>

Install a newer version from [python.org](https://www.python.org/downloads/) on macOS, or with `sudo dnf install python3` on Fedora.

To use a Python that already has NumPy and pandas, start the app with its path:

```sh
QDP_PYTHON=/path/to/python npm start
```

</details>

Your code, notes, progress, submissions, scores, interviews, drill answers and imported problems are stored in `~/.quantdevprep`, outside of the repository. They survive a `git pull`. Restart the app after a pull to load new content.

> [!WARNING]
> **QuantDevPrep is not a sandbox.** It runs C++ and Python code directly on your computer, with your user's permissions. Importing or checking a problem already runs its code.
>
> - Only import zips you trust.
> - Never expose the app to the internet or to other computers. It listens only on `127.0.0.1` and has no login. Do not put it behind a proxy, a tunnel or port forwarding.

## How it works

```mermaid
flowchart LR
    UI["React + Monaco<br>in the browser"] <--> API["Fastify server<br>127.0.0.1"]
    API <--> DB[("SQLite")]
    API --> Q["Queue<br>one job at a time"]
    Q --> C["C++"]
    Q --> P["Python"]
    C --> T1["Tests"] --> S["ASan + UBSan,<br>then TSan"] --> B["Benchmark"]
    P --> X["Syntax check"] --> T2["Tests"]
```

**Run** uses the visible tests of the current stage. **Submit** also uses the hidden ones and saves the result. You pass a stage when all its tests pass and the sanitizers find nothing.

- **Separate builds.** The tests, ASan with UBSan, TSan and the benchmark (`-O2`) are four different C++20 builds. ASan and TSan cannot work in the same program, and both would ruin a benchmark.
- **One process per test.** A crash, a deadlock or an endless loop stops only that test. Time and output are limited.
- **Sanitizers that prove themselves.** At the start, the app gives every sanitizer a program with a real bug. If one does not find it on your computer, it is shown as "Not available" and does not block you.
- **Benchmarks for comparison.** They run after everything else has passed, and never decide whether you pass.
- **Python in isolation.** It ignores your own Python settings and packages. There are no sanitizers and no benchmark.

A trading strategy uses the same queue and the same limits, but there are no tests. All days of a run share one process and one time limit. After a practice run in C++, the first day runs again with ASan and UBSan.

When a test fails, you see both values. For a table, the wrong cells are marked:

![A failed Python test with the expected and the actual table, and the wrong cells in red](docs/python.png)

## Add your own problem

A problem is a zip with a statement, starter code, tests and a model solution for each stage. The format is described in [docs/problem-format.md](docs/problem-format.md), and for Python in [docs/python-problems.md](docs/python-problems.md).

Open **Add problem** and choose the zip. The app runs the model solution of every stage against its tests, so a broken problem never reaches your list. Then review the draft and publish it.

If you already have a problem with the same id, the app asks before it replaces it. Both must have the same language, and your progress is kept. An imported problem is used instead of a bundled one with the same id, and the files in `problems/` do not change.

<details>
<summary>Commands for problems in the repository</summary>

The bundled problems are normal folders, `problems/<id>/`.

```sh
npm run add-problem -- file.zip                       # check a zip and unpack it there
npm run check-problems                                # verify all bundled problems and interviews
npm run check-problems -- slot-map py-sharpe-monitor  # or only these
npm run dummy-zip                                     # build a tiny example, build/dummy.zip
```

If the tools for one language are missing, its problems are listed as not checked.

</details>

## Development

```sh
npm test            # builds the app and runs all tests
npm run typecheck
npm run check-challenges                 # run the simple and the reference strategy of every challenge
npm run check-challenges -- quote-maker  # or only of these
npm run check-drills                     # check the format of all drills
```

The browser tests need Chrome and are skipped without it. The checks with NumPy and pandas only run if `QDP_PYTHON` is set.

| Folder | Content |
|---|---|
| `web/` | The interface: React, Vite and the Monaco editor |
| `server/` | The API, the database and the runners: Fastify and SQLite |
| `cpp/`, `python/` | The small libraries that the problems and challenges use: tests, benchmarks and scores |
| `problems/` | The 74 bundled problems |
| `challenges/` | The 13 trading challenges |
| `interviews/` | The 8 interviews. Spoilers! |
| `drills/` | The quiz, the scenarios and the probability problems |

## Licence

[MIT](LICENSE). Built with [Claude Code](https://claude.com/claude-code).
