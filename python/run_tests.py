"""Runs the tests of a Python problem. The app starts it like this:

    python -I -B run_tests.py <project> --check <results>          looks for syntax errors
    python -I -B run_tests.py <project> --list <results>           lists the tests
    python -I -B run_tests.py <project> --run <index> <results>    runs one test

The project folder contains the user's files, support/ and tests/. Results are
JSON lines in the same format as those of the C++ test program.
"""
import ast
import importlib.util
import os
import sys
import time
import traceback

HERE = os.path.dirname(os.path.realpath(__file__))
sys.path.insert(0, HERE)
import qdp_test  # noqa: E402

TEST_FILES = ("tests/visible_tests.py", "tests/hidden_tests.py")


def read(project, name):
    with open(os.path.join(project, name), encoding="utf-8") as file:
        return file.read()


def check(project):
    """Reports every file that Python cannot even read."""
    for folder, folders, names in os.walk(project):
        folders.sort()
        for name in sorted(names):
            path = os.path.relpath(os.path.join(folder, name), project)
            if not name.endswith(".py"):
                continue
            try:
                compile(read(project, path), path, "exec", dont_inherit=True)
            except SyntaxError as error:
                qdp_test._write(type="diagnostic", file=path, line=error.lineno or 0, column=error.offset or 0,
                                message=f"{type(error).__name__}: {error.msg}", detail=(error.text or "").rstrip())


def tests(project):
    """All tests in the order of the files. The files are read, not executed."""
    found = []
    for name in TEST_FILES:
        if os.path.exists(os.path.join(project, name)):
            for node in ast.parse(read(project, name)).body:
                if isinstance(node, ast.FunctionDef) and node.name.startswith("test_"):
                    found.append((node.name, name, node.lineno))
    return found


def run(project, index):
    name, file, _ = tests(project)[index]
    sys.path[:0] = [project, os.path.join(project, "support")]
    start = time.perf_counter()
    try:
        path = os.path.join(project, file)
        spec = importlib.util.spec_from_file_location("qdp_tests", path)
        module = importlib.util.module_from_spec(spec)
        sys.modules["qdp_tests"] = module
        spec.loader.exec_module(module)
        start = time.perf_counter()  # do not count the imports
        getattr(module, name)()
    except qdp_test.CheckFailed:
        pass
    except Exception as error:
        qdp_test._write(type="exception", message=qdp_test._cut(f"{type(error).__name__}: {error}"))
        # Only the lines in the project, and nothing from the hidden tests.
        hidden = os.path.join(project, TEST_FILES[1])
        frames = [f for f in traceback.extract_tb(error.__traceback__)
                  if f.filename.startswith(project + os.sep) and f.filename != hidden]
        print("".join(traceback.format_list(frames)) + f"{type(error).__name__}: {error}", file=sys.stderr)
    qdp_test._write(type="end", ms=(time.perf_counter() - start) * 1000)


def main():
    project, mode, *rest = sys.argv[1:]
    project = os.path.realpath(project)
    qdp_test._open_results(rest[-1], project)
    if mode == "--check":
        check(project)
        qdp_test._write(type="end")
    elif mode == "--list":
        for name, file, line in tests(project):
            qdp_test._write(type="test", name=name, file=file, line=line)
        qdp_test._write(type="end")
    elif mode == "--run":
        run(project, int(rest[0]))
    else:
        sys.exit(f"Unknown mode {mode}")


if __name__ == "__main__":
    main()
