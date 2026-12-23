"""The checks that Python tests use.

    from qdp_test import check, check_close, check_eq, check_frame, check_raises

    def test_mean():
        check_eq(mean([1, 2, 3]), 2)

A test is a function at the top level of a test file whose name starts with
test_. It has no parameters. It stops at its first failed check. Every test
runs in its own process.
"""
import ast
import json
import linecache
import math
import os
import sys

_LIMIT = 4000
_results = -1
_project = ""


class CheckFailed(Exception):
    """Ends the test. The failure is already in the results file."""


def _open_results(path, project):
    global _results, _project
    _results = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    _project = os.path.join(os.path.realpath(project), "")


def _write(**line):
    # Written at once, so earlier results survive a later crash.
    data = (json.dumps(line, ensure_ascii=True) + "\n").encode()
    while data:
        data = data[os.write(_results, data):]


def _cut(text, limit=_LIMIT):
    return text if len(text) <= limit else text[:limit] + "..."


def _text(value):
    try:
        if hasattr(value, "to_string"):
            # Only a DataFrame has columns, and only its to_string accepts max_cols.
            text = value.to_string(max_rows=40, **({"max_cols": 20} if hasattr(value, "columns") else {}))
        else:
            text = repr(value)
    except Exception as error:
        text = f"<{type(value).__name__} that cannot be shown: {error}>"
    return _cut(text)


def _short(path):
    path = os.path.realpath(path)
    return path[len(_project):] if path.startswith(_project) else path


def _where():
    """The file and line of the check, and the source of its first argument."""
    frame = sys._getframe(1)
    while frame.f_code.co_filename == __file__:
        frame = frame.f_back
    path, line = frame.f_code.co_filename, frame.f_lineno
    source = "".join(linecache.getlines(path))
    expression = linecache.getline(path, line).strip()
    try:
        calls = [
            node for node in ast.walk(ast.parse(source))
            if isinstance(node, ast.Call) and node.args and node.lineno <= line <= node.end_lineno
            and isinstance(node.func, ast.Name) and node.func.id.startswith("check")
        ]
        if calls:
            inner = min(calls, key=lambda node: node.end_lineno - node.lineno)
            expression = ast.get_source_segment(source, inner.args[0]) or expression
    except SyntaxError:
        pass
    return {"file": _short(path), "line": line, "expression": _cut(expression, 1000)}


def _fail(**extra):
    _write(type="failure", **_where(), **extra)
    raise CheckFailed


def _same(actual, expected):
    try:
        result = actual == expected
    except ValueError:  # arrays and Series of different lengths, or with different labels
        return False
    if getattr(result, "ndim", 0) > 0:  # arrays and tables, but not the numpy bool of two single numbers
        return getattr(actual, "shape", None) == getattr(expected, "shape", None) and bool(result.all(axis=None))
    return bool(result)


def _close(actual, expected, tolerance):
    """Compares numbers, and everything that contains numbers. NaN equals NaN."""
    if hasattr(actual, "tolist"):
        actual = actual.tolist()
    if hasattr(expected, "tolist"):
        expected = expected.tolist()
    if isinstance(expected, dict):
        return (isinstance(actual, dict) and actual.keys() == expected.keys()
                and all(_close(actual[k], expected[k], tolerance) for k in expected))
    if isinstance(expected, (list, tuple)):
        return (isinstance(actual, (list, tuple)) and len(actual) == len(expected)
                and all(_close(a, e, tolerance) for a, e in zip(actual, expected)))
    if isinstance(expected, (int, float)) and not isinstance(expected, bool):
        if not isinstance(actual, (int, float)) or isinstance(actual, bool):
            return False
        if math.isnan(expected) or math.isnan(actual):
            return math.isnan(expected) and math.isnan(actual)
        return actual == expected or abs(actual - expected) <= tolerance
    return actual == expected


def check(condition):
    """Fails if the condition is false."""
    if not condition:
        _fail()


def check_eq(actual, expected):
    """Fails unless actual == expected, and shows both."""
    if not _same(actual, expected):
        _fail(expected=_text(expected), actual=_text(actual))


def check_close(actual, expected, tolerance=1e-9):
    """Like check_eq, but numbers may differ by the tolerance, and NaN equals NaN.

    It also works for lists, tuples, dicts, arrays and Series of numbers.
    """
    if not _close(actual, expected, tolerance):
        _fail(expected=_text(expected), actual=_text(actual))


def check_frame(actual, expected, tolerance=1e-9):
    """Compares two DataFrames: columns, index and values, all in the same order.

    Names of the index and types of the columns are not compared.
    """
    if not hasattr(actual, "columns"):
        _fail(expected="a DataFrame", actual=_text(actual))
    if list(actual.columns) != list(expected.columns):
        _fail(expected=f"columns {list(expected.columns)}", actual=f"columns {list(actual.columns)}")

    if (len(actual) == len(expected) and list(actual.index) == list(expected.index)
            and all(_close(actual[c], expected[c], tolerance) for c in expected.columns)):
        return

    # Only the part around the first difference, because tables can be long.
    a = list(actual.itertuples(name=None))
    e = list(expected.itertuples(name=None))
    first = next((i for i, (x, y) in enumerate(zip(a, e)) if not _close(x, y, tolerance)), min(len(a), len(e)))
    part = slice(max(0, first - 10), first + 30)

    def rows(table):
        return [[f"{v:.10g}" if isinstance(v, float) else str(v) for v in row] for row in table[part]]

    _fail(columns=[["", *map(str, expected.columns)]], expectedRows=rows(e), actualRows=rows(a))


def check_raises(error, function, *arguments, **named):
    """Fails unless the call raises this type of exception."""
    try:
        result = function(*arguments, **named)
    except error:
        return
    _fail(expected=f"raises {error.__name__}", actual=f"returns {_text(result)}")
