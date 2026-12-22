# QuantDevPrep

QuantDevPrep is a local web app for practising C++ and Python interview problems: object-oriented design and low-level code in C++, and research, data and simulation tasks in Python. It is for people preparing for developer and quant interviews, for example at trading firms.

You solve a problem in stages, in an editor in your browser. Your code runs and is tested on your own computer. There are no accounts, and the app works offline once it is installed.

![The workspace with the problem on the left, the editor on the right and the test results below](docs/workspace.png)

The repository comes with 39 original problems, 29 in C++ and 10 in Python, listed in [problems/README.md](problems/README.md). You can add your own as zip files.

> [!WARNING]
> **QuantDevPrep is not a sandbox.** It runs C++ and Python code directly on your computer, with your user's permissions. Importing or checking a problem already runs its code.
>
> - Only import zips you trust.
> - Never expose the app to the internet or to other computers. It listens only on `127.0.0.1` and has no login. Do not put it behind a proxy, a tunnel or port forwarding.

## Install and start

You need macOS or Fedora Linux, Node.js 22.12 or newer, and clang++ or g++ with C++20. Python problems also need [Python 3.11 or newer](#python-problems).

**macOS:** install Node.js from [nodejs.org](https://nodejs.org), and Apple's Command Line Tools with:

```sh
xcode-select --install
```

**Fedora:**

```sh
sudo dnf install git nodejs npm clang compiler-rt
```

Then:

```sh
git clone https://github.com/jason-dennis/QuantDevPrep.git
cd QuantDevPrep
npm install
npm start
```

Open http://localhost:4747. Press Ctrl+C in the terminal to stop the app. Your code, notes, progress, submissions and imported problems are stored in `~/.quantdevprep`, so they survive a `git pull`. Restart the app after a pull to load new problems.

### Python problems

C++ and Python problems are separate. The switch at the top of the problem list and the dashboard changes between them, and each side works without the tools of the other one.

If `python3 --version` is older than 3.11, install a newer Python from [python.org](https://www.python.org/downloads/) on macOS, or with `sudo dnf install python3` on Fedora. Then run this once in the `QuantDevPrep` folder:

```sh
npm run setup-python
```

It creates a virtual environment in `~/.quantdevprep/python` and downloads NumPy and pandas into it. The Python of your computer does not change. To use another Python that already has both packages, start the app with its path:

```sh
QDP_PYTHON=/path/to/python npm start
```

## Add a problem

1. Create a zip as described in [docs/problem-format.md](docs/problem-format.md), and for Python in [docs/python-problems.md](docs/python-problems.md). It holds the starter code, and for each stage a description, tests and a model solution. Hints and a benchmark are optional.
2. Open **Add problem** and choose the zip. The app checks the files, then runs the model solution of every stage against its tests.
3. Review the draft and publish it.

If the id belongs to a problem that you already have, the app asks whether to replace it. Both must have the same language. Your progress is kept. An imported problem is used instead of a bundled one with the same id, and the files in `problems/` do not change.

To try the app with a tiny example, run this and import `build/dummy.zip`:

```sh
npm run dummy-zip
```

### In the repository

The bundled problems are normal folders, `problems/<id>/`. This command checks a zip in the same way and unpacks it there. It asks before it replaces a problem.

```sh
npm run add-problem -- file.zip
```

These commands verify all bundled problems, or only the given ones:

```sh
npm run check-problems
npm run check-problems -- slot-map py-sharpe-monitor
```

If the tools for one language are missing, its problems are listed as not checked.

## How the C++ runner works

**Run** uses the visible tests of the current stage. **Submit** uses all its tests, then the sanitizers and the benchmark, and saves the result.

- **Separate builds:** the tests, ASan with UBSan, TSan, and the benchmark (`-O2`) are each built on their own, all as C++20.
- **One process per test:** a crash or an endless loop stops only that test. Time and output are limited, and only one job runs at a time.
- **Sanitizers:** every test runs again with the sanitizers that the problem enables. At startup the app checks that each one finds a real bug. One that does not work on your computer is shown as "Not available" and does not block you.
- **Benchmark:** it runs if everything else passed, and reports p50 and p99 latency and throughput. It never decides whether you pass a stage.

You pass a stage when all its tests pass and the sanitizers find nothing.

## How the Python runner works

**Run** and **Submit** use the same tests as in C++, but there are no sanitizers and no benchmark. You pass a stage when all its tests pass.

- **Syntax check:** it takes the place of compiling, and reports the errors of all files at once.
- **One process per test:** an exception, an early exit or an endless loop fails only that test. Time and output are limited in the same way.
- **Isolated:** your own Python settings and packages are not used, only the environment above.

The tests of the app itself (`npm test`) use NumPy and pandas only if `QDP_PYTHON` is set, and skip those checks otherwise.

## Licence

[MIT](LICENSE). Built with [Claude Code](https://claude.com/claude-code).
