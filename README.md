# QuantDevPrep

QuantDevPrep is a local web app for practising C++ low-level and object-oriented design interview problems. It is for people preparing for C++ developer interviews, for example at trading firms.

You solve a problem in stages, in an editor in your browser. Your code is compiled and tested on your own computer. There are no accounts, and the app works offline once it is installed.

![The workspace with the problem on the left, the editor on the right and the test results below](docs/workspace.png)

The repository comes with 29 original problems, listed in [problems/README.md](problems/README.md). You can add your own as zip files.

> [!WARNING]
> **QuantDevPrep is not a sandbox.** It compiles and runs C++ code directly on your computer, with your user's permissions. Importing or checking a problem already runs its code.
>
> - Only import zips you trust.
> - Never expose the app to the internet or to other computers. It listens only on `127.0.0.1` and has no login. Do not put it behind a proxy, a tunnel or port forwarding.

## Install and start

You need macOS or Fedora Linux, Node.js 22.12 or newer, and clang++ or g++ with C++20.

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

## Add a problem

1. Create a zip as described in [docs/problem-format.md](docs/problem-format.md). It holds the starter code, and for each stage a description, tests and a model solution. Hints and a benchmark are optional.
2. Open **Add problem** and choose the zip. The app checks the files, then runs the model solution of every stage against its tests.
3. Review the draft and publish it.

If the id belongs to a problem that you already have, the app asks whether to replace it. Your progress is kept. An imported problem is used instead of a bundled one with the same id, and the files in `problems/` do not change.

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
npm run check-problems -- slot-map spsc-queue
```

## How the C++ runner works

**Run** uses the visible tests of the current stage. **Submit** uses all its tests, then the sanitizers and the benchmark, and saves the result.

- **Separate builds:** the tests, ASan with UBSan, TSan, and the benchmark (`-O2`) are each built on their own, all as C++20.
- **One process per test:** a crash or an endless loop stops only that test. Time and output are limited, and only one job runs at a time.
- **Sanitizers:** every test runs again with the sanitizers that the problem enables. At startup the app checks that each one finds a real bug. One that does not work on your computer is shown as "Not available" and does not block you.
- **Benchmark:** it runs if everything else passed, and reports p50 and p99 latency and throughput. It never decides whether you pass a stage.

You pass a stage when all its tests pass and the sanitizers find nothing.

## Licence

[MIT](LICENSE). Built with [Claude Code](https://claude.com/claude-code).
