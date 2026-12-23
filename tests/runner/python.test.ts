import { chmodSync, existsSync, mkdirSync, mkdtempSync, readdirSync, realpathSync, rmSync, writeFileSync } from 'node:fs';
import { execFile } from 'node:child_process';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { afterAll, describe, expect, test } from 'vitest';
import { detectPython, findBasePython, pythonFinder, runPythonJob, type PythonResult } from '../../server/runner/python.ts';
import type { JobKind, JobSpec, Limits, ProgressEvent } from '../../server/runner/types.ts';
import { toView } from '../../server/workspace/view.ts';
import { hasPackages, python } from '../python.ts';

// A folder of its own, to see that no job leaves anything behind.
process.env.TMPDIR = realpathSync(mkdtempSync(join(tmpdir(), 'quantdevprep-python-')));
afterAll(() => rmSync(tmpdir(), { recursive: true, force: true }));

const off = { asan: false, ubsan: false, tsan: false, benchmark: false };
const spec = (visibleTests: string, code = '', rest: Partial<JobSpec> = {}): JobSpec =>
  ({ language: 'python', files: { 'mine.py': code }, support: {}, visibleTests, checks: off, ...rest });
const job = (s: JobSpec, kind: JobKind = 'run', limits: Partial<Limits> = {}, report?: (e: ProgressEvent) => void) =>
  runPythonJob(s, kind, python!, report, limits);
const only = async (visibleTests: string, code = '', limits: Partial<Limits> = {}) => {
  const result = await job(spec(visibleTests, code), 'run', limits);
  expect(result).toMatchObject({ passed: false, compile: { ok: true } });
  return result.tests[0]!;
};

describe.skipIf(!python).concurrent('Python runner', () => {
  test('pass: Submit adds the hidden tests, and there are no sanitizers and no benchmark', async () => {
    const s = spec('from qdp_test import check_eq\nfrom mine import double\nfrom helper import TWO\n\ndef test_double():\n    check_eq(double(TWO), 4)\n',
      'def double(x):\n    return 2 * x\n', { support: { 'helper.py': 'TWO = 2\n' }, hiddenTests: 'from qdp_test import check\n\ndef test_other():\n    check(True)\n' });
    const events: ProgressEvent[] = [];
    const run = await job(s);
    const submit = await job(s, 'submit', {}, (e) => events.push(e));
    expect(run.tests.map((t) => [t.name, t.status])).toEqual([['test_double', 'passed']]);
    expect(submit).toMatchObject({ language: 'python', passed: true, tests: [{ name: 'test_double', hidden: false, status: 'passed' }, { name: 'test_other', hidden: true, status: 'passed' }] });
    expect(new Set(events.map((e) => e.step))).toEqual(new Set(['compile', 'tests']));
    for (const result of [run, submit, toView(submit, s.visibleTests)]) {
      expect(result).not.toHaveProperty('sanitizers');
      expect(result).not.toHaveProperty('bench');
    }
  });

  test('failed check: both values, the line and the printed text', async () => {
    const t = await only('from qdp_test import check_eq\n\ndef test_a():\n    print("größer")\n    check_eq(1 + 1, 3)\n');
    expect(t).toMatchObject({ status: 'failed', stdout: 'größer\n', failures: [{ file: 'tests/visible_tests.py', line: 5, expression: '1 + 1', expected: '3', actual: '2' }] });
  });

  test('exception: the message, and the lines of the project without its temporary folder', async () => {
    const t = await only('from mine import f\n\ndef test_a():\n    f()\n', 'def f():\n    raise KeyError("x")\n');
    expect(t).toMatchObject({ status: 'failed', message: "Uncaught exception: KeyError: 'x'" });
    expect(t.stderr).toContain('File "mine.py", line 2');
    expect(t.stderr).not.toContain('quantdevprep');
  });

  test('syntax error: no test runs, and every file is reported', async () => {
    const r = await job(spec('def test_a():\n    pass\n', 'x = 1\ndef f(:\n', { support: { 'helper.py': 'if x\n' } }));
    expect(r).toMatchObject({ passed: false, tests: [], compile: { ok: false, diagnostics: [
      { kind: 'error', file: 'mine.py', line: 2, message: expect.stringContaining('SyntaxError') }, { file: 'support/helper.py', line: 1 },
    ] } });
  });

  test('a syntax error in the hidden tests does not show their code', async () => {
    const r = await job(spec('def test_a():\n    pass\n', '', { hiddenTests: 'def test_b():\n    SECRET = = 1\n' }), 'submit');
    const view = JSON.stringify(toView(r, ''));
    expect(view).toContain('In the hidden tests');
    expect(view).not.toMatch(/SECRET|hidden_tests/);
  });

  test('endless loop: only this test stops, and what it printed is kept', async () => {
    const r = await job(spec('def test_a():\n    print("started")\n    while True:\n        pass\n\ndef test_b():\n    pass\n'), 'run', { testMs: 2000 });
    expect(r.tests).toMatchObject([{ name: 'test_a', status: 'timeout', message: 'Stopped after 2 s', stdout: 'started\n' }, { name: 'test_b', status: 'passed' }]);
  });

  test.each(['import sys\n\ndef test_a():\n    print("bye")\n    sys.exit(0)\n', 'import os\n\ndef test_a():\n    print("bye")\n    os._exit(0)\n'])(
    'early exit is never a pass, also with code 0 (%#)', async (code) => {
      expect(await only(code)).toMatchObject({ status: 'crashed', message: 'The program exited early with code 0', stdout: 'bye\n' });
    });

  // Not SIGSEGV: macOS would open a crash report on every run of the tests.
  test('a crash of the interpreter is named', async () => {
    expect(await only('import os, signal\n\ndef test_a():\n    os.kill(os.getpid(), signal.SIGKILL)\n')).toMatchObject({ status: 'crashed', message: expect.stringContaining('SIGKILL') });
  });

  test('tests do not see the packages, settings and files of the user', async () => {
    const r = await job(spec('import os, sys\nfrom qdp_test import check, check_eq\n\ndef test_a():\n    check(sys.flags.isolated)\n    check_eq(os.listdir("."), [])\n'));
    expect(r.passed).toBe(true);
  });

  test.skipIf(!hasPackages)('check_eq shows arrays and Series of different lengths', async () => {
    const r = await job(spec(`import numpy as np
import pandas as pd
from qdp_test import check_eq

def test_arrays():
    check_eq(np.array([1, 2]), np.array([1, 2, 3]))

def test_series():
    check_eq(pd.Series([10, 20]), pd.Series([10, 20, 30]))

def test_equal():
    check_eq(np.array([1, 2]), np.array([1, 2]))
    check_eq(pd.Series([1, 2]), pd.Series([1, 2]))
`));
    expect(r.tests).toMatchObject([
      { name: 'test_arrays', status: 'failed', message: '', failures: [{ expected: 'array([1, 2, 3])', actual: 'array([1, 2])' }] },
      { name: 'test_series', status: 'failed', message: '', failures: [{ expected: expect.stringMatching(/^0\s+10\n1\s+20\n2\s+30$/), actual: expect.stringMatching(/^0\s+10\n1\s+20$/) }] },
      { name: 'test_equal', status: 'passed' },
    ]);
  });

  test.skipIf(!hasPackages)('check_eq compares single NumPy numbers by value, and arrays also by shape', async () => {
    const equal = ['np.float64(1.0), 1.0', '1.0, np.float64(1.0)', 'np.int64(3), 3', 'np.bool_(True), True', 'np.int64(3), np.float64(3.0)', 'pd.Series([1, 2]).sum(), 3'];
    const different = [
      'np.float64(1.0), 2.0', 'np.bool_(True), False',
      '1.0, np.array([1.0])', 'np.array([1.0]), 1.0', 'np.float64(1.0), np.array([1.0])', 'pd.Series([1.0]), 1.0',
      'np.array([1, 1]), np.array([1])', 'np.array([1, 2]), np.array([1, 2, 3])', 'pd.Series([1, 2]), pd.Series([1, 2, 3])',
      'np.array([]), np.array([1.0])', 'np.array([1.0]), np.array([])', 'np.array([]), np.array([1.0, 2.0])', 'pd.Series([], dtype=float), pd.Series([1.0])',
    ];
    const all = [...equal, ...different];
    const r = await job(spec(`import numpy as np\nimport pandas as pd\nfrom qdp_test import check_eq\n${all.map((c, i) => `\ndef test_${i}():\n    check_eq(${c})\n`).join('')}`));
    expect(r.tests.map((t, i) => `${all[i]}: ${t.status}, ${t.failures.length}`)).toEqual([...equal.map((c) => `${c}: passed, 0`), ...different.map((c) => `${c}: failed, 1`)]);
  });
});

test('Python jobs leave no folders behind', () => {
  expect(readdirSync(tmpdir()).filter((n) => n.startsWith('quantdevprep-'))).toEqual([]);
});

describe('finding Python', () => {
  const folder = () => mkdtempSync(join(tmpdir(), 'fake-'));
  /** A program that answers like a Python with this version and these packages. */
  const fake = (path: string, version: number[], missing: string[] = []): string => {
    writeFileSync(path, `#!/bin/sh\necho '${JSON.stringify({ version, missing, found: ['numpy 2.0.0', 'pandas 2.2.0'] })}'\n`);
    chmodSync(path, 0o755);
    return path;
  };
  const why = async (result: Promise<PythonResult>): Promise<string> => {
    const r = await result;
    return r.ok ? 'found' : r.message;
  };

  test('says what is missing and what to do', async () => {
    const dir = folder();
    expect(await why(detectPython('', join(dir, 'python')))).toContain('npm run setup-python');
    expect(await why(detectPython(join(dir, 'nothing')))).toContain('QDP_PYTHON is set to');
    expect(await why(detectPython(fake(join(dir, 'old'), [3, 9, 6])))).toContain('it is Python 3.9.6, but 3.11 or newer is needed');
    expect(await why(detectPython(fake(join(dir, 'bare'), [3, 12, 1], ['numpy is not installed'])))).toContain('numpy is not installed');
    expect(await detectPython(fake(join(dir, 'good'), [3, 11, 0]))).toMatchObject({ ok: true, python: { version: 'Python 3.11.0', packages: 'numpy 2.0.0, pandas 2.2.0' } });
    expect(await why(findBasePython([join(dir, 'old'), join(dir, 'nothing')]))).toMatch(/No Python 3\.11 or newer was found\..*3\.9\.6/);
  });

  test('no restart is needed after the setup, or after the environment is gone', async () => {
    const dir = join(folder(), 'python');
    const find = pythonFinder(() => detectPython('', dir));
    expect((await find()).ok).toBe(false);
    mkdirSync(join(dir, 'bin'), { recursive: true });
    fake(join(dir, 'bin/python'), [3, 13, 0]);
    expect((await find()).ok).toBe(true);
    rmSync(join(dir, 'bin/python'));
    expect(await why(find())).toContain('to repair it');
  });

  test('the setup never empties a folder that is not an environment', async () => {
    const data = folder();
    mkdirSync(join(data, 'python'));
    writeFileSync(join(data, 'python/mine.txt'), 'keep');
    const { QDP_PYTHON: _, ...env } = process.env;
    const output = await new Promise<string>((resolve) => {
      execFile(process.execPath, ['--import', 'tsx', 'server/runner/setup-python.ts'], { env: { ...env, QDP_DATA_DIR: data } }, (_e, out, err) => resolve(out + err));
    });
    expect(output).toContain('is not a Python environment. Nothing was changed.');
    expect(existsSync(join(data, 'python/mine.txt'))).toBe(true);
  });
});
