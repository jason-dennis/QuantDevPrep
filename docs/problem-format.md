# Problem format, version 1

A problem is a zip, or a folder in `problems/`, with a `problem.json`, starter code, and one folder per stage. This page describes everything the app accepts. A [complete example](#complete-example) is at the end.

It describes C++ problems. A Python problem uses the same format, with the differences in [python-problems.md](python-problems.md).

> Importing a problem compiles and runs the code in the zip on your computer, without a sandbox. Only import zips you trust.

## Layout

```
problem.json
starter/                        files the user starts with
support/                        optional helper headers for tests and benchmarks
stages/01/description.md
stages/01/tests/visible.cpp
stages/01/tests/hidden.cpp      optional
stages/01/hints/1.md, 2.md ...  optional
stages/01/solution/             complete version of every editable file at this stage
stages/01/bench.cpp             optional
stages/02/ ...
```

- These files may be at the top of the zip or inside **one** wrapping folder.
- `__MACOSX`, `.DS_Store` and `._*` files are ignored. Any other file that is not described here is an error, so typing mistakes are found.
- Every file is UTF-8 text.
- File names inside `starter/` and `support/` use letters, digits and `_ . + -`, and start with a letter, digit or `_`. Two names must not differ only in upper and lower case.

To create the zip, run this inside the problem's folder:

```sh
zip -r ../my-problem.zip .
```

### Not allowed

- Absolute paths, `..`, backslashes, symbolic links and encrypted files.
- A zip over 20 MB, more than 50 MB unpacked, a single file over 5 MB, or more than 2000 entries.

## problem.json

All fields except `description` and `language` are required, and unknown fields are errors.

| Field | Value |
|---|---|
| `formatVersion` | The number `1`. |
| `id` | The permanent identity: lowercase letters, digits and single hyphens, up to 64 characters. For example `lru-cache`. |
| `title` | One line, up to 100 characters. |
| `language` | Optional. `"cpp"` (the default) or `"python"`. A problem has exactly one language, and it cannot change later. |
| `category` | One line, up to 60 characters. Problems with exactly the same text are grouped together. The app has no fixed list. |
| `description` | Optional. A short introduction to the whole problem in [Markdown](#markdown), up to 2000 characters. The workspace shows it above the stages. Leave the field out if you do not need one. In JSON, write a line break as `\n`. |
| `difficulty` | `"Easy"`, `"Medium"` or `"Hard"`. |
| `mode` | `"single"` for one file, without a file tree. `"multi"` for several files. |
| `checks` | Object with `asan`, `ubsan`, `tsan` and `benchmark`, each `true` or `false`. |
| `readOnly` | Paths inside `starter/` that the user cannot change, such as `"include/types.h"`. Use `[]` if there are none. |
| `stages` | List of 1 to 99 objects, each with only a `title` (one line, up to 100 characters). The first belongs to `stages/01`, the second to `stages/02`, and so on. |

**Changing a problem:** import a new zip with the same `id`. The app asks before it replaces anything, and submissions, notes, progress and code in progress are kept. With a different `id` it is a different problem. The new version must have the same `language`.

## starter/

The files the user sees when they open the problem. The same files are used in every stage: the user's code carries over from one stage to the next.

- Allowed types: `.h .hh .hpp .hxx .inl .ipp .tpp .cpp .cc .cxx`. Every `.cpp`, `.cc` and `.cxx` file is compiled.
- `"single"` needs exactly one file, and it must be editable.
- At least one file must be editable.
- Do not define `main()`. The test and benchmark programs have their own.
- Reserved names: `tests/`, `support/`, `bench.cpp`, and `test.h`, `bench.h` and `qdp/` at the top or inside `include/`.
- Users cannot add files. Include every file they will need in later stages, even if it is almost empty.
- The starter code does not have to compile or pass anything.

## support/

Header files that tests and benchmarks can include, for example with your own check macros. Only header types are allowed. The user does not edit these files.

## stages/NN/

Folders are numbered with two digits: `01`, `02`, and so on. There must be exactly one for each entry in `stages`.

### description.md

What to build in this stage, in [Markdown](#markdown). An introduction to the whole problem belongs in `description` in `problem.json`, not here.

#### Markdown

Descriptions support:

- paragraphs, separated by an empty line (single line breaks are joined)
- headings that start with `#`
- lists whose items start with `- `
- `` `inline code` ``
- code blocks between lines of three backticks

### tests/visible.cpp and tests/hidden.cpp

Tests written with [`test.h`](#testh). **Run** uses the visible tests, and **Submit** uses both files.

- Each file needs at least one `TEST`, and names must be unique within the stage.
- Only the tests of the current stage run. Repeat earlier tests if a later stage must not break them.
- The user can read the visible tests. For a hidden test they see only its name, its result, and its expected and actual values, so do not put the answer in a hidden test's name.
- Both files are compiled into one program. Mark helper functions `static` and put helper types in an unnamed namespace, or put them in `support/`.

### hints/

`1.md`, `2.md` and so on, without gaps. They are revealed one at a time, in this order. Keep each to a short paragraph. `` `inline code` `` works here too.

### solution/

The model solution as it stands at the end of this stage. It contains **every editable file** of `starter/`, at the same path, also the ones that did not change. It must not contain read-only or new files.

### bench.cpp

A benchmark written with [`bench.h`](#benchh). It needs `"benchmark": true`, and then at least one stage must have a benchmark. Stages without this file have no benchmark. Results never decide whether a stage is passed.

## test.h

```cpp
#include "test.h"

TEST(name_of_the_test) {
    CHECK(book.empty());
    CHECK_EQ(book.size(), 0);
}
```

| Macro | Meaning |
|---|---|
| `TEST(name)` | Defines a test. The name is a C++ identifier. |
| `CHECK(condition)` | Fails if the condition is false. |
| `CHECK_EQ(actual, expected)` | Fails unless `actual == expected`, and shows both values. |

- A test stops at its first failed check. An uncaught exception also fails the test.
- Every test runs in its own process, so a crash does not affect the others, and global state does not carry over.
- Values are shown for numbers, strings, enums, pointers, `std::optional`, pairs, tuples, containers and every type with an `operator<<`. `qdp::to_text(value)` gives the same text.
- If an argument contains a comma outside parentheses, wrap it: `CHECK_EQ((std::pair<int, int>{1, 2}), result)`.

### Tables

Results with several columns are easier to read as a table. `qdp::check_table` fails unless both tables are equal, and the app marks the cells that differ:

```cpp
qdp::check_table(QDP_HERE(expression), column_names, actual_rows, expected_rows);
```

`column_names` is a list of strings, and rows are a `std::vector<qdp::Row>`, where a `qdp::Row` is a `std::vector<std::string>`. It is best used in a macro in `support/`:

```cpp
#pragma once
#include <vector>
#include "test.h"
#include "types.h"

inline std::vector<qdp::Row> trade_rows(const std::vector<Trade>& trades) {
    std::vector<qdp::Row> rows;
    for (const Trade& t : trades)
        rows.push_back({qdp::to_text(t.id), qdp::to_text(t.price)});
    return rows;
}

#define CHECK_TRADES(actual, ...)                            \
    qdp::check_table(QDP_HERE(actual), {"id", "price"},      \
                     trade_rows(actual),                     \
                     trade_rows(std::vector<Trade> __VA_ARGS__))
```

A test can then say `CHECK_TRADES(book.add(order), {{1, 10050}, {2, 10040}});`.

## bench.h

```cpp
#include "bench.h"

BENCH("1,000,000 operations: 60% add, 40% cancel") {
    OrderBook book;                                  // setup, not timed
    bench.run(1'000'000, [&](std::size_t i) {
        qdp::keep(book.add(make_order(i)));          // one operation
    });
}
```

- One `BENCH` per file. Its text is shown above the results.
- `bench.run(operations, function)` calls the function once per operation, with a counter that starts at 0. Call it exactly once.
- `qdp::keep(value)` stops the compiler from removing work whose result is not used.
- The app shows p50 latency, p99 latency and throughput. Operations are timed in batches of 32, because clocks are too coarse for a single fast one. The percentiles are therefore over batch averages. For slow operations, choose another batch size with `bench.run(operations, batch, function)`.
- Use the same input every time, for example a random generator with a fixed seed, so that runs can be compared.

## How the code is built

- C++20, with `clang++` or `g++`, whichever is found.
- Include paths: the project folder, `include/`, and `support/`. So `include/types.h` is included as `"types.h"`.
- The project folder contains the starter files at their own paths, for example `src/book.cpp`.

| Build | Used for |
|---|---|
| `-O1 -Wall -Wextra` | tests |
| `-O1`, ASan and UBSan | all tests again, if enabled |
| `-O1`, TSan | all tests again, if enabled |
| `-O2 -DNDEBUG` | benchmark |

Time limits: 60 s to compile each file, 10 s per test, 60 s for all tests of a stage, and 60 s for the benchmark. Sanitizer builds get three times as long to run.

## What the import checks

1. **The files.** Everything on this page is checked before any code runs, and all mistakes are listed at once.
2. **The solutions.** For each stage, the model solution is built with the read-only files. All visible and hidden tests must pass, the enabled sanitizers must be clean, and the benchmark must finish. The import stops at the first stage that fails and shows the output.

A sanitizer that your computer cannot run is skipped, and the import says so.

If everything passes, the problem is saved as a draft. You can review it and then publish it.

## Problems in the repository

The folder `problems/` holds the bundled problems. Each one is unpacked in `problems/<id>/`, with `problem.json` directly inside, and the folder name must be the `id`. Files next to these folders, such as `problems/README.md`, are ignored.

- **At startup** the app reads this folder and checks only the format. It compiles nothing. An invalid problem is skipped, and the terminal shows why.
- **`npm run add-problem -- file.zip`** makes both checks above, then unpacks the zip into `problems/<id>/`. It asks before it replaces a problem.
- **`npm run check-problems`** makes both checks for every bundled problem and prints a summary. Add ids to check only those: `npm run check-problems -- slot-map spsc-queue`.

Progress, submissions, notes and code are never stored here. They are in `~/.quantdevprep`, linked by `id`, so do not change the `id` of a problem.

A problem that you import in the app with the `id` of a bundled one is stored in `~/.quantdevprep/problems/<id>/` and used instead. To return to the bundled version, stop the app and delete that folder.

## Complete example

A small problem that uses every part of the format. Create each file with the content below it.

#### `problem.json`

```json
{
  "formatVersion": 1,
  "id": "example-counter",
  "title": "Event Counter",
  "category": "Examples",
  "description": "Build a small class that counts events. Counts never go below zero.",
  "difficulty": "Easy",
  "mode": "multi",
  "checks": { "asan": true, "ubsan": true, "tsan": false, "benchmark": true },
  "readOnly": ["include/types.h"],
  "stages": [
    { "title": "Count events" },
    { "title": "Reset the counter" }
  ]
}
```

#### `starter/include/types.h`

```cpp
#pragma once
#include <cstdint>

using Count = std::uint64_t;
```

#### `starter/include/counter.h`

```cpp
#pragma once
#include "types.h"

class Counter {
public:
    void add();
    Count total() const;

private:
    Count total_ = 0;
};
```

#### `starter/src/counter.cpp`

```cpp
#include "counter.h"

void Counter::add() {
    // TODO
}

Count Counter::total() const {
    return 0;  // TODO
}
```

#### `support/counter_checks.h`

```cpp
#pragma once
#include "counter.h"
#include "test.h"

#define CHECK_TOTAL(counter, expected) CHECK_EQ((counter).total(), expected)
```

#### `stages/01/description.md`

````markdown
Build a counter for events.

- `add()` counts one event.
- `total()` returns how many events were counted.

```
Counter c;
c.add();
c.total();  -> 1
```
````

#### `stages/01/tests/visible.cpp`

```cpp
#include "counter_checks.h"

TEST(starts_at_zero) {
    Counter c;
    CHECK_TOTAL(c, 0);
}

TEST(counts_one_event) {
    Counter c;
    c.add();
    CHECK_TOTAL(c, 1);
}
```

#### `stages/01/tests/hidden.cpp`

```cpp
#include "counter_checks.h"

TEST(counts_many_events) {
    Counter c;
    for (int i = 0; i < 1000; ++i) c.add();
    CHECK_TOTAL(c, 1000);
}
```

#### `stages/01/hints/1.md`

```markdown
The class already has a member that can hold the number of events.
```

#### `stages/01/solution/include/counter.h`

```cpp
#pragma once
#include "types.h"

class Counter {
public:
    void add();
    Count total() const;

private:
    Count total_ = 0;
};
```

#### `stages/01/solution/src/counter.cpp`

```cpp
#include "counter.h"

void Counter::add() { ++total_; }

Count Counter::total() const { return total_; }
```

#### `stages/02/description.md`

```markdown
Add `reset()`, which sets the counter back to zero.
```

#### `stages/02/tests/visible.cpp`

```cpp
#include "counter_checks.h"

TEST(reset_sets_zero) {
    Counter c;
    c.add();
    c.reset();
    CHECK_TOTAL(c, 0);
}
```

#### `stages/02/solution/include/counter.h`

```cpp
#pragma once
#include "types.h"

class Counter {
public:
    void add();
    void reset();
    Count total() const;

private:
    Count total_ = 0;
};
```

#### `stages/02/solution/src/counter.cpp`

```cpp
#include "counter.h"

void Counter::add() { ++total_; }

void Counter::reset() { total_ = 0; }

Count Counter::total() const { return total_; }
```

#### `stages/02/bench.cpp`

```cpp
#include "bench.h"
#include "counter.h"

BENCH("1,000,000 calls of add()") {
    Counter c;
    bench.run(1'000'000, [&](std::size_t) {
        c.add();
        qdp::keep(c);
    });
}
```
