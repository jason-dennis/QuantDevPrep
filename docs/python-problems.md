# Python problems

A problem has exactly one language. C++ problems are described in [problem-format.md](problem-format.md). Python problems use the same layout, with the differences on this page.

## problem.json

There is one more optional field:

| Field | Value |
|---|---|
| `language` | `"cpp"` or `"python"`. Without this field, it is a C++ problem. |

For `"python"`, all four values in `checks` must be `false`, because sanitizers and the C++ benchmark do not exist for Python.

## Files

| C++ | Python |
|---|---|
| `starter/`: C++ files | only `.py` files |
| `support/`: headers | only `.py` files, imported by their name |
| `stages/NN/tests/visible.cpp`, `hidden.cpp` | `visible.py`, `hidden.py` |
| `stages/NN/bench.cpp` | not allowed |
| `solution/`, `hints/`, `description.md` | the same |

- A Python problem contains no C++ files, and a C++ problem contains no Python files.
- File names in `starter/` and `support/` must be valid module names: letters, digits and `_`, not starting with a digit. `qdp_test`, `qdp_tests` and `run_tests` are reserved, and so are the names of modules of the standard library, `numpy` and `pandas`.
- Keywords of Python, such as `class` or `import`, are not allowed as file names, because these files could not be imported.
- `starter/` and `support/` must not use the same name, because tests could import only one of the two files.

## Tests

```python
from inventory import Inventory
from qdp_test import check, check_close, check_eq, check_frame, check_raises


def test_add():
    check_eq(Inventory().add("apple"), 1)
```

A test is a function without parameters at the top level of the file. Its name starts with `test_` and must be unique within the stage. A test with parameters is an error, and so is an `async` test. Everything else in the file is a helper. A test stops at its first failed check, and an exception also fails it. Every test runs in its own process and is stopped after 10 seconds.

| Function | Meaning |
|---|---|
| `check(condition)` | Fails if the condition is false. |
| `check_eq(actual, expected)` | Fails unless both are equal, and shows both. |
| `check_close(actual, expected, tolerance=1e-9)` | The same for numbers and for lists, tuples, dicts, arrays and Series of numbers. NaN equals NaN. |
| `check_frame(actual, expected, tolerance=1e-9)` | Compares two DataFrames, including the order of rows and columns. The app shows both tables. |
| `check_raises(error, function, *arguments)` | Fails unless the call raises this exception. |

## How the app runs Python

The runner writes the same project folder as for C++: the user's files at the top, `support/`, `tests/visible_tests.py` and `tests/hidden_tests.py`. Then it starts `python/run_tests.py` in an empty folder:

```
python -I -B -u run_tests.py <project> --check <results>          in place of compiling
python -I -B -u run_tests.py <project> --list <results>
python -I -B -u run_tests.py <project> --run <index> <results>
```

`-u` keeps what a program printed, also if it stops early or takes too long.

The results file has the same JSON lines as the C++ test program (`test`, `failure`, `exception`, `end`). `--check` writes one more type for each syntax error:

```
{"type": "diagnostic", "file": "x.py", "line": 3, "column": 5, "message": "...", "detail": "..."}
```

The last line is always `{"type": "end"}`. If it is missing, the process stopped early.

## The Python environment

Python 3.11 or newer with the packages in `python/requirements.txt`. The app uses a virtual environment of its own in the data folder, so it does not change the Python of the computer. `QDP_PYTHON` selects another interpreter that already has the packages.
